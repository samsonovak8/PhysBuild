#pragma once

#include <iosfwd>
#include <string>

#include "facade/SubmissionFacade.hpp"

namespace physbuild {

class ConsoleMenu {
public:
    ConsoleMenu(SubmissionFacade& facade, std::istream& input, std::ostream& output, bool useColor);
    void run();

private:
    bool prompt(const std::string& label, std::string& value);
    void submit();
    void showSummary();
    void printCard(const SubmitResult& result);
    void printSummary(const AssignmentSummary& summary);
    std::string paint(const std::string& value, const char* color) const;

    SubmissionFacade& facade_;
    std::istream& input_;
    std::ostream& output_;
    bool useColor_;
};

}  // namespace physbuild
