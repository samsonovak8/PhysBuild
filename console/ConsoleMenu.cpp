#include "console/ConsoleMenu.hpp"

#include <cstdlib>
#include <istream>
#include <ostream>

#include "common/Errors.hpp"
#include "common/TextUtils.hpp"

namespace physbuild {
namespace {

constexpr const char* kGreen = "\033[32m";
constexpr const char* kRed = "\033[31m";
constexpr const char* kYellow = "\033[33m";
constexpr const char* kReset = "\033[0m";

const std::string kLine(64, '-');

std::string normalizePath(std::string path) {
    path = text::trim(path);
    if (path.size() >= 2 && (path.front() == '\'' || path.front() == '"') &&
        path.back() == path.front()) {
        path = path.substr(1, path.size() - 2);
    }
    if (path.rfind("~/", 0) == 0) {
        if (const char* home = std::getenv("HOME")) {
            path = std::string(home) + path.substr(1);
        }
    }
    return path;
}

}  // namespace

ConsoleMenu::ConsoleMenu(SubmissionFacade& facade, std::istream& input,
                         std::ostream& output, bool useColor)
    : facade_(facade), input_(input), output_(output), useColor_(useColor) {}

std::string ConsoleMenu::paint(const std::string& value, const char* color) const {
    return useColor_ ? color + value + kReset : value;
}

bool ConsoleMenu::prompt(const std::string& label, std::string& value) {
    output_ << label << ": " << std::flush;
    return static_cast<bool>(std::getline(input_, value));
}

void ConsoleMenu::run() {
    for (;;) {
        output_ << "\n=== physbuild: если зелёное - можно спать ===\n"
                << "1. [Студент] Отправить работу на проверку\n"
                << "2. [Преподаватель] Сводка по заданию\n"
                << "0. Выход\n";
        std::string choice;
        if (!prompt("Выбор", choice)) {
            output_ << '\n';
            return;
        }
        choice = text::trim(choice);
        try {
            if (choice == "1") {
                submit();
            } else if (choice == "2") {
                showSummary();
            } else if (choice == "0") {
                return;
            } else {
                output_ << "Нет такого пункта. Введите 1, 2 или 0.\n";
            }
        } catch (const BaseError& error) {
            output_ << paint(std::string("Ошибка: ") + error.what(), kRed) << '\n';
        } catch (const std::exception& error) {
            output_ << paint(std::string("Внутренняя ошибка: ") + error.what(), kRed) << '\n';
        }
    }
}

void ConsoleMenu::submit() {
    std::string student;
    std::string assignment;
    std::string path;
    if (!prompt("Студент", student) || !prompt("Задание (например, lab1)", assignment) ||
        !prompt("Путь к файлу (.zip или исходник)", path)) {
        return;
    }
    printCard(facade_.submitWork(student, assignment, normalizePath(path)));
}

void ConsoleMenu::showSummary() {
    std::string assignment;
    if (!prompt("Задание", assignment)) {
        return;
    }
    printSummary(facade_.getAssignmentSummary(assignment));
}

void ConsoleMenu::printCard(const SubmitResult& result) {
    const Submission& s = result.submission;
    output_ << '\n' << kLine << '\n'
            << "Сдача " << s.id << ", попытка " << s.attempt << '\n'
            << "Студент: " << s.student << '\n'
            << "Задание: " << s.assignmentId << '\n'
            << "Файл:    " << s.fileName << '\n'
            << "Принято: " << s.submittedAt << '\n'
            << kLine << '\n';

    if (!result.report) {
        output_ << paint("Файл сохранён, но НЕ ПРОВЕРЕН: " + result.analysisError, kYellow)
                << '\n'
                << "Отправьте работу повторно позже.\n"
                << kLine << '\n';
        return;
    }

    for (const auto& check : result.report->checks) {
        std::string mark;
        switch (check.level) {
            case CheckLevel::Passed: mark = paint("[ OK ]", kGreen); break;
            case CheckLevel::Warning: mark = paint("[WARN]", kYellow); break;
            case CheckLevel::Failed: mark = paint("[FAIL]", kRed); break;
        }
        output_ << mark << ' ' << check.name << ": " << check.details << '\n';
    }
    output_ << kLine << '\n'
            << (result.report->success() ? paint("ИТОГ: СОБРАЛОСЬ", kGreen) : paint("ИТОГ: НЕ СОБРАЛОСЬ", kRed))
            << '\n'
            << kLine << '\n';
}

void ConsoleMenu::printSummary(const AssignmentSummary& summary) {
    output_ << "\nСводка по заданию " << summary.assignmentId << '\n' << kLine << '\n';
    if (!summary.warning.empty()) {
        output_ << paint("Отчёты недоступны: " + summary.warning, kYellow) << '\n';
    }
    if (summary.rows.empty()) {
        output_ << "Сдач по этому заданию нет.\n";
        return;
    }

    output_ << "Сдача | Студент | Попытка | Результат\n";
    for (const auto& row : summary.rows) {
        const Submission& s = row.submission;
        output_ << s.id << " | " << s.student << " | " << s.attempt
                << (row.latestAttempt ? "*" : "") << " | ";
        if (!row.report) {
            output_ << paint("НЕ ПРОВЕРЕНО", kYellow) << '\n';
            continue;
        }
        output_ << (row.report->success() ? paint("ЗЕЛЁНЫЙ", kGreen) : paint("КРАСНЫЙ", kRed)) << '\n';
        for (const auto& check : row.report->checks) {
            if (check.level != CheckLevel::Passed) {
                output_ << "    - " << check.name << ": " << check.details << '\n';
            }
        }
    }
    output_ << kLine << '\n'
            << "* - последняя попытка. По последним попыткам: студентов " << summary.students
            << ", зелёных " << summary.passed << ", красных " << summary.failed
            << ", не проверено " << summary.unchecked << ".\n";
}

}  // namespace physbuild
