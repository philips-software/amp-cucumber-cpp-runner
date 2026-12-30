#include "cucumber_cpp/library/support/BindingValidation.hpp"
#include "cucumber/cucumber-expressions/Expression.hpp"
#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber/cucumber-expressions/RegularExpression.hpp"
#include "cucumber/cucumber-expressions/SourceLocation.hpp"
#include "cucumber/cucumber-expressions/TreeRegexp.hpp"
#include "cucumber/gherkin/Demangle.hpp"
#include "fmt/format.h"
#include <cstddef>
#include <exception>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <vector>

namespace cucumber_cpp::library::support
{
    namespace
    {
        std::string TypeName(std::type_index type)
        {
            const auto demangled = cucumber::gherkin::detail::Demangle(type.name());
            return demangled != nullptr ? std::string{ demangled.get() } : std::string{ type.name() };
        }

        std::vector<std::string> ExpressionParameters(const std::string& pattern)
        {
            std::vector<std::string> names;
            // Syntax has already been validated by Expression; only locate unescaped placeholders.
            for (std::size_t index = 0; index < pattern.size(); ++index)
            {
                if (pattern[index] == '\\')
                {
                    ++index;
                }
                else if (pattern[index] == '{')
                {
                    std::string name;
                    for (++index; index < pattern.size() && pattern[index] != '}'; ++index)
                    {
                        if (pattern[index] == '\\')
                        {
                            ++index;
                        }
                        if (index < pattern.size())
                        {
                            name += pattern[index];
                        }
                    }
                    names.push_back(name);
                }
            }
            return names;
        }

        std::vector<std::string> ParameterNames(const std::string& pattern,
            cucumber::cucumber_expressions::ParameterRegistry& parameterRegistry)
        {
            if (!pattern.empty() && (pattern.front() == '^' || pattern.back() == '$'))
            {
                const cucumber::cucumber_expressions::RegularExpression validated{ pattern, parameterRegistry };
                const cucumber::cucumber_expressions::TreeRegexp tree{ pattern };
                std::vector<std::string> names;
                for (const auto& group : tree.RootBuilder().Children())
                {
                    const auto* parameter = parameterRegistry.LookupByRegexp(std::string{ group.Pattern() });
                    names.push_back(parameter != nullptr ? parameter->name : "");
                }
                return names;
            }

            const cucumber::cucumber_expressions::Expression validated{ pattern, parameterRegistry };
            return ExpressionParameters(pattern);
        }
    }

    void ValidateBindingStep(const std::string& pattern, const std::vector<std::type_index>& argumentTypes,
        cucumber::cucumber_expressions::ParameterRegistry& parameterRegistry,
        cucumber::cucumber_expressions::SourceLocation location)
    {
        const auto context = fmt::format("Binding step at {}:{} for pattern '{}': ", location.file_name(), location.line(), pattern);
        std::vector<std::string> names;
        try
        {
            names = ParameterNames(pattern, parameterRegistry);
        }
        catch (const std::exception& error)
        {
            throw std::runtime_error{ fmt::format("{}invalid expression: {}", context, error.what()) };
        }

        if (names.size() != argumentTypes.size())
        {
            throw std::runtime_error{ fmt::format("{}expected {} expression arguments, actual {}", context, names.size(), argumentTypes.size()) };
        }

        for (std::size_t index = 0; index < names.size(); ++index)
        {
            const auto& name = names[index];
            const auto parameterContext = fmt::format("{}parameter {} {{{}}}: ", context, index + 1, name);
            const auto expected = cucumber::cucumber_expressions::ConverterRegistry::ValueType(name);
            if (!expected)
            {
                throw std::runtime_error{ fmt::format("{}expected converter, actual missing; argument type {}", parameterContext, TypeName(argumentTypes[index])) };
            }

            if (*expected != argumentTypes[index])
            {
                throw std::runtime_error{ fmt::format("{}expected {}, actual {}", parameterContext, TypeName(*expected), TypeName(argumentTypes[index])) };
            }
        }
    }
}
