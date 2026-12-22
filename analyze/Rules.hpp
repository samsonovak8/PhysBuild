#pragma once

#include <memory>
#include <vector>

#include "analyze/ArtifactSnapshot.hpp"
#include "common/Models.hpp"

namespace physbuild {

class IRule {
public:
    virtual ~IRule() = default;

    virtual bool appliesTo(const ArtifactSnapshot&) const { return true; }

    virtual CheckResult check(const ArtifactSnapshot& project) const = 0;
};

using RuleList = std::vector<std::unique_ptr<IRule>>;

class NotEmptyRule : public IRule {
public:
    CheckResult check(const ArtifactSnapshot& project) const override;
};

class SourcesRule : public IRule {
public:
    CheckResult check(const ArtifactSnapshot& project) const override;
};

class ArchiveOnlyRule : public IRule {
public:
    CheckResult check(const ArtifactSnapshot& project) const override;
};

class ArchiveRule : public IRule {
public:
    bool appliesTo(const ArtifactSnapshot& project) const {
        return project.isArchive;
    }
};

class ReadmeRule : public ArchiveRule {
public:
    CheckResult check(const ArtifactSnapshot& project) const override;
};

class BuildEntryRule : public ArchiveRule {
public:
    CheckResult check(const ArtifactSnapshot& project) const override;
};

class CleanProjectRule : public ArchiveRule {
public:
    CheckResult check(const ArtifactSnapshot& project) const override;
};

enum class RuleTemplate { Default, SourceOnly, ArchiveRequired };

RuleList makeDefaultRules();

RuleList makeRulesForTemplate(RuleTemplate ruleTemplate);

}  // namespace physbuild
