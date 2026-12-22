#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>

#include <unistd.h>

#include "analyze/AnalysisService.hpp"
#include "console/ConsoleMenu.hpp"
#include "facade/SubmissionFacade.hpp"
#include "fakes/UnavailableAnalyzer.hpp"
#include "fakes/UnavailableStore.hpp"
#include "store/FileStore.hpp"

namespace {

void printUsage(std::ostream& out) {
    out << "Использование: physbuild [--data ДИРЕКТОРИЯ] [--fail store|analyze]"
        << " [--template ИМЯ_ПРАВИЛА]\n"
        << "  --data      где хранить данные (по умолчанию ./physbuild-data)\n"
        << "  --fail      имитировать недоступность сервиса\n"
        << "  --template  правила: default | source-only | archive-required\n";
}

bool parseRuleTemplate(const std::string& value, physbuild::RuleTemplate& result) {
    using physbuild::RuleTemplate;
    if (value == "default") {
        result = RuleTemplate::Default;
        return true;
    }
    if (value == "source-only") {
        result = RuleTemplate::SourceOnly;
        return true;
    }
    if (value == "archive-required") {
        result = RuleTemplate::ArchiveRequired;
        return true;
    }
    return false;
}

}  // namespace

int main(int argc, char* argv[]) {
    using namespace physbuild;

    std::filesystem::path data = "physbuild-data";
    physbuild::RuleTemplate ruleTemplate = physbuild::RuleTemplate::Default;
    bool failStore = false;
    bool failAnalyze = false;

    for (int i = 1; i < argc; ++i) {
        const std::string option = argv[i];
        if (option == "--help" || option == "-h") {
            printUsage(std::cout);
            return 0;
        }
        const std::string value = i + 1 < argc ? argv[i + 1] : "";
        if (option == "--data" && !value.empty()) {
            data = value;
        } else if (option == "--fail" && value == "store") {
            failStore = true;
        } else if (option == "--fail" && value == "analyze") {
            failAnalyze = true;
        } else if (option == "--template" && !value.empty()) {
            if (!parseRuleTemplate(value, ruleTemplate)) {
                std::cerr << "Неизвестный шаблон правил: " << value << '\n';
                printUsage(std::cerr);
                return 2;
            }
        } else {
            std::cerr << "Неверный аргумент: " << option << '\n';
            printUsage(std::cerr);
            return 2;
        }
        ++i;
    }

    std::unique_ptr<IFileStore> store;
    if (failStore) {
        store = std::make_unique<UnavailableStore>();
    } else {
        store = std::make_unique<FileStore>(data / "store");
    }

    std::unique_ptr<IAnalysisService> analyzer;
    if (failAnalyze) {
        analyzer = std::make_unique<UnavailableAnalyzer>();
    } else {
        analyzer = std::make_unique<AnalysisService>(data / "analyze", makeRulesForTemplate(ruleTemplate));
    }

    SubmissionFacade facade(*store, *analyzer);
    const bool useColor = isatty(STDOUT_FILENO) != 0 && std::getenv("NO_COLOR") == nullptr;
    ConsoleMenu(facade, std::cin, std::cout, useColor).run();
    return 0;
}
