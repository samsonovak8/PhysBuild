#include "analyze/Rules.hpp"

#include <algorithm>
#include <set>

#include "analyze/ArtifactInspector.hpp"
#include "common/TextUtils.hpp"

namespace physbuild {
namespace {

CheckResult passed(const std::string& name, const std::string& details) {
    return {name, CheckLevel::Passed, details};
}

CheckResult failed(const std::string& name, const std::string& details) {
    return {name, CheckLevel::Failed, details};
}

}  // namespace

CheckResult NotEmptyRule::check(const ArtifactSnapshot& project) const {
    const bool hasContent = std::any_of(project.files.begin(), project.files.end(),
                                        [](const ProjectFile& f) { return f.size > 0; });
    if (!hasContent) {
        return failed("Проект не пуст", "нет ни одного непустого файла проекта");
    }
    return passed("Проект не пуст", "файлов: " + std::to_string(project.files.size()));
}

CheckResult ReadmeRule::check(const ArtifactSnapshot& project) const {
    if (!project.hasReadme) {
        return failed("README", "в корне проекта нет README, README.md или README.txt");
    }
    return passed("README", "README найден");
}

CheckResult SourcesRule::check(const ArtifactSnapshot& project) const {
    const auto count = std::count_if(
        project.files.begin(), project.files.end(), [](const ProjectFile& f) {
            return f.size > 0 && isSourceFile(f.path);
        });
    if (count == 0) {
        return failed("Исходный код", "не найдено непустых файлов с исходным кодом");
    }
    return passed("Исходный код", "файлов с кодом: " + std::to_string(count));
}

CheckResult BuildEntryRule::check(const ArtifactSnapshot& project) const {
    static const std::set<std::string> buildFiles = {
        "CMakeLists.txt",
        "Makefile",
        "makefile",
        "meson.build",
        "pyproject.toml",
        "setup.py"
    };
    static const std::set<std::string> entryPoints = {
        "main.c",
        "main.cc",
        "main.cpp",
        "main.cxx",
        "main.py",
        "__main__.py"
    };

    for (const auto& file : project.files) {
        const bool atRoot = file.path.find('/') == std::string::npos;
        if (atRoot && file.size > 0 && buildFiles.count(file.path) != 0) {
            return passed("Сборка", "найден файл сборки: " + file.path);
        }
    }
    for (const auto& file : project.files) {
        if (file.size > 0 && entryPoints.count(text::baseName(file.path)) != 0) {
            return passed("Сборка", "найдена точка входа: " + file.path);
        }
    }
    return failed("Сборка", "нет файла сборки в корне и нет точки входа (main.*, index.*)");
}

CheckResult CleanProjectRule::check(const ArtifactSnapshot& project) const {
    if (project.clutter.empty()) {
        return passed("Чистота архива", "лишних файлов нет");
    }
    constexpr std::size_t kShown = 3;
    std::string details = "лишнее в архиве: ";
    for (std::size_t i = 0; i < project.clutter.size() && i < kShown; ++i) {
        details += (i == 0 ? "" : ", ") + project.clutter[i];
    }
    if (project.clutter.size() > kShown) {
        details += " и ещё " + std::to_string(project.clutter.size() - kShown);
    }
    return {"Чистота архива", CheckLevel::Warning, details};
}

CheckResult ArchiveOnlyRule::check(const ArtifactSnapshot& project) const {
    if (!project.isArchive) {
        return failed("Формат сдачи", "ожидается ZIP-архив проекта");
    }
    return passed("Формат сдачи", "ZIP-архив");
}

RuleList makeDefaultRules() {
    RuleList rules;
    rules.push_back(std::make_unique<NotEmptyRule>());
    rules.push_back(std::make_unique<ReadmeRule>());
    rules.push_back(std::make_unique<SourcesRule>());
    rules.push_back(std::make_unique<BuildEntryRule>());
    rules.push_back(std::make_unique<CleanProjectRule>());
    return rules;
}

RuleList makeRulesForTemplate(RuleTemplate ruleTemplate) {
    switch (ruleTemplate) {
        case RuleTemplate::Default:
            return makeDefaultRules();
        case RuleTemplate::SourceOnly: {
            RuleList rules;
            rules.push_back(std::make_unique<NotEmptyRule>());
            rules.push_back(std::make_unique<SourcesRule>());
            return rules;
        }
        case RuleTemplate::ArchiveRequired: {
            RuleList rules = makeDefaultRules();
            rules.insert(rules.begin(), std::make_unique<ArchiveOnlyRule>());
            return rules;
        }
        default: 
            return makeDefaultRules();
    }
}

}  // namespace physbuild
