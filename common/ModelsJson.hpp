#pragma once

#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

#include "common/Models.hpp"

namespace physbuild {

inline const char* toString(CheckLevel level) {
    switch (level) {
        case CheckLevel::Passed: return "passed";
        case CheckLevel::Warning: return "warning";
        case CheckLevel::Failed: return "failed";
    }
    return "failed";
}

inline CheckLevel checkLevelFromString(const std::string& value) {
    if (value == "passed") return CheckLevel::Passed;
    if (value == "warning") return CheckLevel::Warning;
    if (value == "failed") return CheckLevel::Failed;
    throw std::invalid_argument("неизвестный результат проверки: " + value);
}

inline const char* toString(BuildStatus status) {
    switch (status) {
        case BuildStatus::Passed: return "PASSED";
        case BuildStatus::PassedWithWarnings: return "PASSED_WITH_WARNINGS";
        case BuildStatus::Failed: return "FAILED";
    }
    return "FAILED";
}

inline BuildStatus buildStatusFromString(const std::string& value) {
    if (value == "PASSED") return BuildStatus::Passed;
    if (value == "PASSED_WITH_WARNINGS") return BuildStatus::PassedWithWarnings;
    if (value == "FAILED") return BuildStatus::Failed;
    throw std::invalid_argument("неизвестный статус отчёта: " + value);
}

inline void to_json(nlohmann::json& j, const Submission& s) {
    j = {{"id", s.id},
         {"student", s.student},
         {"assignment_id", s.assignmentId},
         {"submitted_at", s.submittedAt},
         {"file_name", s.fileName},
         {"artifact_ref", s.artifactRef},
         {"attempt", s.attempt}};
}

inline void from_json(const nlohmann::json& j, Submission& s) {
    s.id = j.at("id").get<std::string>();
    s.student = j.at("student").get<std::string>();
    s.assignmentId = j.at("assignment_id").get<std::string>();
    s.submittedAt = j.at("submitted_at").get<std::string>();
    s.fileName = j.at("file_name").get<std::string>();
    s.artifactRef = j.at("artifact_ref").get<std::string>();
    s.attempt = j.at("attempt").get<int>();
}

inline void to_json(nlohmann::json& j, const CheckResult& c) {
    j = {{"name", c.name},
         {"result", toString(c.level)},
         {"details", c.details}};
}

inline void from_json(const nlohmann::json& j, CheckResult& c) {
    c.name = j.at("name").get<std::string>();
    c.level = checkLevelFromString(j.at("result").get<std::string>());
    c.details = j.at("details").get<std::string>();
}

inline void to_json(nlohmann::json& j, const BuildReport& r) {
    j = {{"submission_id", r.submissionId},
         {"assignment_id", r.assignmentId},
         {"created_at", r.createdAt},
         {"status", toString(r.status)},
         {"checks", r.checks}};
}

inline void from_json(const nlohmann::json& j, BuildReport& r) {
    r.submissionId = j.at("submission_id").get<std::string>();
    r.assignmentId = j.at("assignment_id").get<std::string>();
    r.createdAt = j.at("created_at").get<std::string>();
    r.status = buildStatusFromString(j.at("status").get<std::string>());
    r.checks = j.at("checks").get<std::vector<CheckResult>>();
}

}  // namespace physbuild