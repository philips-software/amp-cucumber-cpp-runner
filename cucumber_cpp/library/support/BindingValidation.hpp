#ifndef CUCUMBER_CPP_LIBRARY_SUPPORT_BINDING_VALIDATION_HPP
#define CUCUMBER_CPP_LIBRARY_SUPPORT_BINDING_VALIDATION_HPP

#include "cucumber/cucumber-expressions/SourceLocation.hpp"
#include <string>
#include <typeindex>
#include <vector>

namespace cucumber::cucumber_expressions
{
    struct ParameterRegistry;
}

namespace cucumber_cpp::library::support
{
    // argumentTypes contains normalized, optional-unwrapped expression arguments only.
    // Expected types are the value types of the converters registered in ConverterRegistry.
    void ValidateBindingStep(const std::string& pattern, const std::vector<std::type_index>& argumentTypes,
        cucumber::cucumber_expressions::ParameterRegistry& parameterRegistry,
        cucumber::cucumber_expressions::SourceLocation location);
}

#endif
