#ifndef SUPPORT_SUPPORT_CODE_LIBRARY_HPP
#define SUPPORT_SUPPORT_CODE_LIBRARY_HPP

#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber/cucumber-expressions/SourceLocation.hpp"
#include "cucumber_cpp/library/support/HookRegistry.hpp"
#include "cucumber_cpp/library/support/StepRegistry.hpp"
#include <variant>

namespace cucumber_cpp::library::support
{
    struct UndefinedParameters;

    struct SupportCodeLibrary
    {
        HookRegistry& hookRegistry;
        StepRegistry& stepRegistry;
        cucumber::cucumber_expressions::ParameterRegistry& parameterRegistry;
        UndefinedParameters& undefinedParameters;
    };

    using Entry = std::variant<HookEntry, StepStringRegistration::Entry>;

    struct SourceLocationOrder
    {
        bool operator()(const cucumber::cucumber_expressions::SourceLocation& lhs, const cucumber::cucumber_expressions::SourceLocation& rhs) const;
    };
}

#endif
