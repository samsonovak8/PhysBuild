#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>

#include <zip.h>

#include "analyze/AnalysisService.hpp"
#include "common/Errors.hpp"
#include "common/JsonFile.hpp"
#include "facade/SubmissionFacade.hpp"
#include "fakes/UnavailableAnalyzer.hpp"
#include "fakes/UnavailableStore.hpp"
#include "store/FileStore.hpp"

namespace fs = std::filesystem;
using namespace physbuild;

namespace physbuild {

void PrintTo(BuildStatus status, std::ostream* os) {
    switch (status) {
        case BuildStatus::Passed: *os << "Passed"; break;
        case BuildStatus::PassedWithWarnings: *os << "PassedWithWarnings"; break;
        case BuildStatus::Failed: *os << "Failed"; break;
    }
}

void PrintTo(CheckLevel level, std::ostream* os) {
    switch (level) {
        case CheckLevel::Passed: *os << "Passed"; break;
        case CheckLevel::Warning: *os << "Warning"; break;
        case CheckLevel::Failed: *os << "Failed"; break;
    }
}

}  // namespace physbuild

namespace {

// Временная директория
struct TempDir {
    fs::path path;

    TempDir() {
        std::string pattern =
            (fs::temp_directory_path() / "physbuild-XXXXXX").string();
        if (mkdtemp(pattern.data()) == nullptr) {
            throw std::runtime_error("не удалось создать временную директорию");
        }
        path = pattern;
    }

    ~TempDir() {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }
};

struct Entry {
    std::string path;
    std::string content;
};

using Entries = std::vector<Entry>;

Artifact makeZip(const Entries& entries, const std::string& name = "work.zip") {
    TempDir dir;
    const fs::path file = dir.path / name;
    int error = 0;
    zip_t* archive = zip_open(file.c_str(), ZIP_CREATE | ZIP_TRUNCATE, &error);
    if (archive == nullptr) {
        throw std::runtime_error("не удалось создать архив");
    }
    for (const auto& [path, content] : entries) {
        zip_source_t* source =
            zip_source_buffer(archive, content.data(), content.size(), 0);
        if (source == nullptr || zip_file_add(archive, path.c_str(), source, 0) < 0) {
            throw std::runtime_error("не удалось добавить файл");
        }
    }
    if (zip_close(archive) != 0) {
        throw std::runtime_error("не удалось закрыть архив");
    }
    return {name, files::readFile(file)};
}

const std::string kReadme(60, 'a');

Entries goodProject(const std::string& prefix = "") {
    return {{prefix + "README.md", kReadme},
            {prefix + "CMakeLists.txt", "project(x)\n"},
            {prefix + "main.cpp", "int main() { return 0; }\n"}};
}

BuildReport analyzeArtifact(const Artifact& artifact) {
    TempDir dir;
    AnalysisService service(dir.path);
    return service.analyze({"1", "lab1", artifact});
}

CheckLevel levelOf(const BuildReport& report, const std::string& name) {
    for (const auto& check : report.checks) {
        if (check.name == name) {
            return check.level;
        }
    }
    ADD_FAILURE() << "нет проверки " << name;
    return CheckLevel::Failed;
}

// Archive tests
TEST(Archive, GoodProjectPasses) {
    EXPECT_EQ(analyzeArtifact(makeZip(goodProject())).status, BuildStatus::Passed);
    EXPECT_EQ(analyzeArtifact(makeZip(goodProject("lab1/"))).status, BuildStatus::Passed);
}

TEST(Archive, EmptyInputsFail) {
    EXPECT_FALSE(analyzeArtifact({"a.zip", ""}).success());
    EXPECT_FALSE(analyzeArtifact(makeZip({{"empty.txt", ""}})).success());

    const std::string emptyZip = std::string("PK\x05\x06", 4) + std::string(18, '\0');
    EXPECT_FALSE(analyzeArtifact({"empty.zip", emptyZip}).success());
}

TEST(Archive, BrokenArchiveFails) {
    EXPECT_FALSE(analyzeArtifact({"a.zip", "это не архив"}).success());

    Artifact truncated = makeZip(goodProject());
    truncated.content.resize(truncated.content.size() / 2);
    EXPECT_FALSE(analyzeArtifact(truncated).success());
}

TEST(Archive, SingleSourceFile) {
    EXPECT_TRUE(analyzeArtifact({"solution.py", "print(1)"}).success());
    EXPECT_FALSE(analyzeArtifact({"notes.txt", "hello"}).success());
}

// Rules tests
TEST(Rules, ReadmePresence) {
    auto withoutReadme = goodProject();
    withoutReadme.erase(withoutReadme.begin());
    EXPECT_EQ(levelOf(analyzeArtifact(makeZip(withoutReadme)), "README"), CheckLevel::Failed);

    auto entries = goodProject();
    entries[0].content.clear();
    EXPECT_EQ(levelOf(analyzeArtifact(makeZip(entries)), "README"), CheckLevel::Passed);

    entries[0].content = "  \n\n ";
    EXPECT_EQ(levelOf(analyzeArtifact(makeZip(entries)), "README"), CheckLevel::Passed);

    entries[0].content = "simple";
    EXPECT_EQ(levelOf(analyzeArtifact(makeZip(entries)), "README"), CheckLevel::Passed);

    entries[0].path = "docs/README.md";
    EXPECT_EQ(levelOf(analyzeArtifact(makeZip(entries)), "README"), CheckLevel::Failed);

    entries[0].path = "README.MD";
    EXPECT_EQ(levelOf(analyzeArtifact(makeZip(entries)), "README"), CheckLevel::Passed);
}

TEST(Rules, SourcesAndBuild) {
    const auto noCode = analyzeArtifact(makeZip({{"README.md", kReadme}}));
    EXPECT_EQ(levelOf(noCode, "Исходный код"), CheckLevel::Failed);
    EXPECT_EQ(levelOf(noCode, "Сборка"), CheckLevel::Failed);

    const auto noEntry = analyzeArtifact(makeZip({{"README.md", kReadme}, {"util.cpp", "int x;"}}));
    EXPECT_EQ(levelOf(noEntry, "Сборка"), CheckLevel::Failed);

    const auto entryInSrc = analyzeArtifact(makeZip({{"README.md", kReadme}, {"src/main.py", "print(1)"}}));
    EXPECT_TRUE(entryInSrc.success());
}

TEST(Rules, ClutterWarning) {
    auto entries = goodProject();
    entries.push_back({"main.o", "binary"});
    entries.push_back({"node_modules/x/index.js", "1"});

    const auto report = analyzeArtifact(makeZip(entries));
    EXPECT_EQ(report.status, BuildStatus::PassedWithWarnings);
    EXPECT_TRUE(report.success());
}

// Store tests
TEST(Store, SaveGetAndPersist) {
    TempDir dir;
    FileStore store(dir.path);

    const auto first = store.save("Student", "lab1", {"a.py", "1"});
    const auto second = store.save("Student", "lab1", {"a.py", "2"});
    store.save("Анна", "lab2", {"a.py", "3"});

    EXPECT_EQ(first.id, "1");
    EXPECT_EQ(second.id, "2");
    EXPECT_EQ(first.attempt, 1);
    EXPECT_EQ(second.attempt, 2);

    EXPECT_EQ(store.get(first.id).content, "1");
    EXPECT_EQ(store.get(second.id).content, "2");
    EXPECT_THROW(store.get("9999"), NotFoundError);
    EXPECT_THROW(store.save("Student", "lab1", {"../evil", "x"}), ValidationError);

    EXPECT_EQ(FileStore(dir.path).listByAssignment("lab1").size(), 2u);
}

TEST(Store, CorruptedData) {
    TempDir dir;
    files::writeFileSafe(dir.path / "submissions.json", "{не json");

    FileStore store(dir.path);
    EXPECT_THROW(store.listByAssignment("lab1"), StorageError);
    EXPECT_THROW(store.save("a", "lab1", {"a.py", "1"}), StorageError);
}

// Reports tests
TEST(Reports, Persist) {
    TempDir dir;
    const auto artifact = makeZip(goodProject());
    AnalysisService(dir.path).analyze({"1", "lab1", artifact});

    const auto reports = AnalysisService(dir.path).listReportsByAssignment("lab1");
    ASSERT_EQ(reports.size(), 1u);
    EXPECT_TRUE(reports[0].success());
    EXPECT_FALSE(reports[0].checks.empty());
    EXPECT_TRUE(AnalysisService(dir.path).listReportsByAssignment("lab2").empty());
}

TEST(Reports, CorruptedReport) {
    TempDir dir;
    files::writeFileSafe(
        dir.path / "reports.json",
        R"([{"submission_id":"S1","assignment_id":"lab1",)"
        R"("created_at":"2026-01-01 00:00:00","status":"BROKEN","checks":[]}])"
    );

    AnalysisService service(dir.path);
    EXPECT_THROW(service.listReportsByAssignment("lab1"), StorageError);
}

// Facade tests
TEST(Facade, EndToEnd) {
    TempDir dir;
    FileStore store(dir.path / "store");
    AnalysisService analyzer(dir.path / "analyze");
    SubmissionFacade facade(store, analyzer);

    files::writeFileSafe(dir.path / "bad.txt", "x");
    files::writeFileSafe(dir.path / "good.py", "print(1)");

    const auto badBoris = facade.submitWork("2Student", "lab1", dir.path / "bad.txt");
    ASSERT_TRUE(badBoris.report.has_value());
    EXPECT_FALSE(badBoris.report->success());

    const auto goodBoris = facade.submitWork(" 2Student ", "lab1", dir.path / "good.py");
    ASSERT_TRUE(goodBoris.report.has_value());
    EXPECT_TRUE(goodBoris.report->success());

    const auto badAnna = facade.submitWork("1Student", "lab1", dir.path / "bad.txt");
    ASSERT_TRUE(badAnna.report.has_value());
    EXPECT_FALSE(badAnna.report->success());

    const auto summary = facade.getAssignmentSummary("lab1");
    EXPECT_EQ(summary.rows.size(), 3u);
    EXPECT_EQ(summary.students, 2u);
    EXPECT_EQ(summary.passed, 1u);
    EXPECT_EQ(summary.failed, 1u);
    EXPECT_EQ(summary.unchecked, 0u);
    EXPECT_EQ(summary.rows.front().submission.student, "1Student");
}

TEST(Facade, Validation) {
    TempDir dir;
    FileStore store(dir.path / "store");
    AnalysisService analyzer(dir.path / "analyze");
    SubmissionFacade facade(store, analyzer);

    EXPECT_THROW(facade.submitWork("", "lab1", "x"), ValidationError);
    EXPECT_THROW(facade.submitWork("a", "  ", "x"), ValidationError);

    EXPECT_THROW(facade.submitWork("\xff", "lab1", "x"), FileNotFoundError);
    EXPECT_THROW(facade.submitWork(std::string(101, 'a'), "lab1", "x"), ValidationError);

    EXPECT_THROW(facade.submitWork("a", "lab1", dir.path / "none"), FileNotFoundError);
    EXPECT_THROW(facade.submitWork("a", "lab1", dir.path), ValidationError);

    EXPECT_TRUE(facade.getAssignmentSummary("lab1").rows.empty());
}

TEST(Facade, AnalyzerUnavailable) {
    TempDir dir;
    FileStore store(dir.path / "store");
    UnavailableAnalyzer analyzer;
    SubmissionFacade facade(store, analyzer);
    files::writeFileSafe(dir.path / "a.py", "print(1)");

    const auto result = facade.submitWork("a", "lab1", dir.path / "a.py");
    EXPECT_FALSE(result.report.has_value());
    EXPECT_FALSE(result.analysisError.empty());
    EXPECT_EQ(store.listByAssignment("lab1").size(), 1u);

    const auto summary = facade.getAssignmentSummary("lab1");
    EXPECT_FALSE(summary.warning.empty());
    EXPECT_EQ(summary.rows.size(), 1u);
    EXPECT_EQ(summary.unchecked, 1u);
}

TEST(Facade, StoreUnavailable) {
    TempDir dir;
    UnavailableStore store;
    AnalysisService analyzer(dir.path / "analyze");
    SubmissionFacade facade(store, analyzer);
    files::writeFileSafe(dir.path / "a.py", "print(1)");

    EXPECT_THROW(facade.submitWork("a", "lab1", dir.path / "a.py"), ServiceUnavailableError);
    EXPECT_THROW(facade.getAssignmentSummary("lab1"), ServiceUnavailableError);
    EXPECT_TRUE(analyzer.listReportsByAssignment("lab1").empty());
}

}  // namespace