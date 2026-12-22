#include "analyze/ArtifactInspector.hpp"

#include <algorithm>
#include <memory>
#include <set>

#include <zip.h>

#include "common/TextUtils.hpp"

namespace physbuild {
namespace {

struct ArchiveCloser {
    void operator()(zip_t* archive) const { zip_discard(archive); }
};

using ArchivePtr = std::unique_ptr<zip_t, ArchiveCloser>;

std::string extensionOf(const std::string& path) {
    const auto slash = path.find_last_of('/');
    const auto dot = path.find_last_of('.');
    if (dot == std::string::npos || (slash != std::string::npos && dot < slash)) {
        return {};
    }
    return text::toLowerAscii(path.substr(dot));
}

bool isIgnoredDirectory(const std::string& name) {
    static const std::set<std::string> names = {
        ".git",
        ".idea",
        ".vscode",
        "__macosx",
        "__pycache__",
        "build"
    };
    const std::string lower = text::toLowerAscii(name);
    return names.count(lower) != 0 || lower.rfind("cmake-build-", 0) == 0;
}

std::string ignoredDirectoryIn(const std::string& path) {
    std::size_t start = 0;
    for (auto slash = path.find('/'); slash != std::string::npos;
         slash = path.find('/', start)) {
        const std::string part = path.substr(start, slash - start);
        if (isIgnoredDirectory(part)) {
            return path.substr(0, slash + 1);
        }
        start = slash + 1;
    }
    return {};
}

bool isClutterFile(const std::string& path) {
    static const std::set<std::string> extensions = {
        ".a",
        ".dll",
        ".exe",
        ".o",
        ".obj",
        ".pyc",
        ".so"
    };
    const std::string name = text::toLowerAscii(text::baseName(path));
    return name == ".ds_store" || name == "thumbs.db" ||
           extensions.count(extensionOf(path)) != 0;
}

bool isReadmeName(const std::string& path) {
    const std::string name = text::toLowerAscii(path);
    return name == "readme" || name == "readme.md" || name == "readme.txt";
}

std::string commonRoot(const std::vector<ProjectFile>& files) {
    if (files.empty()) {
        return {};
    }
    const auto slash = files.front().path.find('/');
    if (slash == std::string::npos) {
        return {};
    }
    const std::string root = files.front().path.substr(0, slash + 1);
    if (text::toLowerAscii(root) == "src/") {
        return {};
    }
    for (const auto& file : files) {
        if (file.path.rfind(root, 0) != 0) {
            return {};
        }
    }
    return root;
}

ArtifactSnapshot unreadable(const std::string& reason) {
    ArtifactSnapshot snapshot;
    snapshot.problem = reason;
    return snapshot;
}

ArtifactSnapshot inspectZip(const std::string& content) {
    zip_error_t error;
    zip_error_init(&error);
    zip_source_t* source =
        zip_source_buffer_create(content.data(), content.size(), 0, &error);
    if (source == nullptr) {
        zip_error_fini(&error);
        return unreadable("не удалось прочитать архив");
    }
    ArchivePtr archive(zip_open_from_source(source, ZIP_RDONLY, &error));
    zip_error_fini(&error);
    if (!archive) {
        zip_source_free(source);
        return unreadable("файл повреждён или не является ZIP-архивом");
    }

    const zip_int64_t total = zip_get_num_entries(archive.get(), 0);
    if (total < 0 || static_cast<std::uint64_t>(total) > 2000) {
        return unreadable("в архиве слишком много файлов");
    }

    ArtifactSnapshot snapshot;
    snapshot.readable = true;
    snapshot.isArchive = true;

    std::set<std::string> ignored;

    for (zip_uint64_t i = 0; i < static_cast<zip_uint64_t>(total); ++i) {
        zip_stat_t info;
        if (zip_stat_index(archive.get(), i, 0, &info) != 0 ||
            (info.valid & ZIP_STAT_NAME) == 0 || (info.valid & ZIP_STAT_SIZE) == 0) {
            return unreadable("не удалось прочитать оглавление архива");
        }
        std::string path = info.name;
        std::replace(path.begin(), path.end(), '\\', '/');
        if (path.empty() || path.back() == '/') {
            continue;
        }
        if ((info.valid & ZIP_STAT_ENCRYPTION_METHOD) != 0 &&
            info.encryption_method != ZIP_EM_NONE) {
            return unreadable("архив защищён паролем");
        }

        const std::string directory = ignoredDirectoryIn(path);
        if (!directory.empty()) {
            ignored.insert(directory);
            continue;
        }
        if (isClutterFile(path)) {
            snapshot.clutter.push_back(path);
            continue;
        }
        snapshot.files.push_back({path, info.size});
    }

    snapshot.clutter.insert(snapshot.clutter.end(), ignored.begin(), ignored.end());

    const std::string root = commonRoot(snapshot.files);
    for (auto& file : snapshot.files) {
        file.path.erase(0, root.size());
        if (file.path.find('/') == std::string::npos && isReadmeName(file.path)) {
            snapshot.hasReadme = true;
        }
    }
    return snapshot;
}

}  // namespace

bool isSourceFile(const std::string& path) {
    static const std::set<std::string> extensions = {
        ".c",
        ".cc",
        ".cpp",
        ".cxx",
        ".h",
        ".hpp",
        ".py"
    };
    return extensions.count(extensionOf(path)) != 0;
}

ArtifactSnapshot inspectArtifact(const Artifact& artifact) {
    if (artifact.content.empty()) {
        return unreadable("файл пуст (0 байт)");
    }
    if (extensionOf(artifact.fileName) == ".zip") {
        return inspectZip(artifact.content);
    }
    ArtifactSnapshot snapshot;
    snapshot.readable = true;
    snapshot.files.push_back({artifact.fileName, artifact.content.size()});
    return snapshot;
}

}  // namespace physbuild