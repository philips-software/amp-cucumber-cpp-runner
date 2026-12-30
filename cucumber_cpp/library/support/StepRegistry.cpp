#include "cucumber_cpp/library/support/StepRegistry.hpp"
#include "cucumber/cucumber-expressions/Argument.hpp"
#include "cucumber/cucumber-expressions/Errors.hpp"
#include "cucumber/cucumber-expressions/Expression.hpp"
#include "cucumber/cucumber-expressions/Matcher.hpp"
#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber/cucumber-expressions/RegularExpression.hpp"
#include "cucumber/messages/UndefinedParameterType.hpp"
#include "cucumber_cpp/library/support/UndefinedParameters.hpp"
#include <list>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace cucumber_cpp::library::support
{
    namespace
    {
        cucumber::cucumber_expressions::Matcher CreateMatcher(const std::string& pattern, cucumber::cucumber_expressions::ParameterRegistry& parameterRegistry)
        {
            if (!pattern.empty() && (pattern.front() == '^' || pattern.back() == '$'))
            {
                return cucumber::cucumber_expressions::Matcher{ std::in_place_type<cucumber::cucumber_expressions::RegularExpression>, pattern, parameterRegistry };
            }

            return cucumber::cucumber_expressions::Matcher{ std::in_place_type<cucumber::cucumber_expressions::Expression>, pattern, parameterRegistry };
        }
    }

    StepRegistry::Definition::Definition(const StepStringRegistration::Entry& entry, cucumber::cucumber_expressions::Matcher matcher)
        : entry{ entry }
        , matcher{ std::move(matcher) }
    {}

    ExpressionPatternType StepRegistry::Definition::PatternType() const
    {
        return std::holds_alternative<cucumber::cucumber_expressions::RegularExpression>(matcher)
                   ? ExpressionPatternType::regularExpression
                   : ExpressionPatternType::cucumberExpression;
    }

    StepRegistry::StepRegistry(cucumber::cucumber_expressions::ParameterRegistry& parameterRegistry, support::UndefinedParameters& undefinedParameters)
        : parameterRegistry{ parameterRegistry }
        , undefinedParameters{ undefinedParameters }
    {
    }

    std::pair<std::vector<std::string>, std::vector<std::vector<cucumber::cucumber_expressions::Argument>>> StepRegistry::FindDefinitions(const std::string& expression) const
    {
        std::pair<std::vector<std::string>, std::vector<std::vector<cucumber::cucumber_expressions::Argument>>> result;
        result.first.reserve(registry.size());
        result.second.reserve(registry.size());

        for (const auto& definition : registry)
        {
            auto match = std::visit(cucumber::cucumber_expressions::MatchVisitor{ expression }, definition.matcher);
            if (match)
            {
                result.first.push_back(definition.entry.id);
                result.second.push_back(std::move(match.value()));
            }
        }

        return result;
    }

    const StepRegistry::Definition& StepRegistry::GetDefinitionById(const std::string& id) const
    {
        return *idToDefinitionMap.at(id);
    }

    const std::list<StepRegistry::Definition>& StepRegistry::StepDefinitions() const
    {
        return registry;
    }

    void StepRegistry::Register(const StepStringRegistration::Entry& entry)
    {
        if (idToDefinitionMap.find(entry.id) != idToDefinitionMap.end())
        {
            return;
        }

        try
        {
            const auto& definition = registry.emplace_back(entry, CreateMatcher(entry.regex, parameterRegistry));
            idToDefinitionMap.emplace(definition.entry.id, &definition);
        }
        catch (const cucumber::cucumber_expressions::UndefinedParameterTypeError& e)
        {
            cucumber::messages::UndefinedParameterType undefinedParameterType;
            undefinedParameterType.expression = e.expression;
            undefinedParameterType.name = e.undefinedParameterName;
            undefinedParameters.definitions.push_back(std::move(undefinedParameterType));
        }
    }
}
