#ifndef CUCUMBER_CPP_STEPREGISTRY_HPP
#define CUCUMBER_CPP_STEPREGISTRY_HPP

#include "cucumber/cucumber-expressions/Argument.hpp"
#include "cucumber/cucumber-expressions/Matcher.hpp"
#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber/cucumber-expressions/SourceLocation.hpp"
#include "cucumber_cpp/library/support/StepType.hpp"
#include "cucumber_cpp/library/util/StepFactory.hpp"
#include <cstdint>
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <typeindex>
#include <utility>
#include <vector>

namespace cucumber_cpp::library::support
{
    struct UndefinedParameters;
}

namespace cucumber_cpp::library::support
{
    enum class ExpressionPatternType : std::uint8_t
    {
        cucumberExpression,
        regularExpression,
    };

    struct StepStringRegistration
    {
        struct Entry
        {
            Entry(StepType type, std::string regex, util::StepFactory factory, cucumber::cucumber_expressions::SourceLocation sourceLocation, std::optional<std::vector<std::type_index>> argumentTypes = std::nullopt)
                : type{ type }
                , regex{ std::move(regex) }
                , factory{ std::move(factory) }
                , sourceLocation{ sourceLocation }
                , argumentTypes{ std::move(argumentTypes) }
            {
            }

            StepType type{};
            std::string regex;
            util::StepFactory factory;
            cucumber::cucumber_expressions::SourceLocation sourceLocation;
            /// Argument types of a binding step, normalized and optional-unwrapped, that BindingSession::Validate compares with the value types of the converters.
            /// @note Unset for legacy step bodies, which keep their unchecked conversions.
            std::optional<std::vector<std::type_index>> argumentTypes;
            std::string id{ "unassigned" };
        };
    };

    struct StepRegistry
    {
        struct Definition
        {
            Definition(const StepStringRegistration::Entry& entry, cucumber::cucumber_expressions::Matcher matcher);

            [[nodiscard]] ExpressionPatternType PatternType() const;

            const StepStringRegistration::Entry& entry;
            cucumber::cucumber_expressions::Matcher matcher;
        };

        StepRegistry(cucumber::cucumber_expressions::ParameterRegistry& parameterRegistry, support::UndefinedParameters& undefinedParameters);

        [[nodiscard]] std::pair<std::vector<std::string>, std::vector<std::vector<cucumber::cucumber_expressions::Argument>>> FindDefinitions(const std::string& expression) const;
        [[nodiscard]] const Definition& GetDefinitionById(const std::string& id) const;
        [[nodiscard]] const std::list<Definition>& StepDefinitions() const;

        // The entry must outlive the registry; it is referenced, not copied.
        void Register(const StepStringRegistration::Entry& entry);

    private:
        cucumber::cucumber_expressions::ParameterRegistry& parameterRegistry;
        support::UndefinedParameters& undefinedParameters;

        // Registration order defines match order; ids are opaque lookup keys.
        std::list<Definition> registry;
        std::map<std::string_view, const Definition*, std::less<>> idToDefinitionMap;
    };
}

#endif
