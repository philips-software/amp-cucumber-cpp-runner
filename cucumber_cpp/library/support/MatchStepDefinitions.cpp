#include "cucumber_cpp/library/support/MatchStepDefinitions.hpp"
#include "cucumber/cucumber-expressions/Argument.hpp"
#include "cucumber/cucumber-expressions/Matcher.hpp"
#include "cucumber/messages/Group.hpp"
#include "cucumber/messages/StepMatchArgument.hpp"
#include "cucumber/messages/StepMatchArgumentsList.hpp"
#include "cucumber/messages/TestStep.hpp"
#include "cucumber_cpp/library/support/StepRegistry.hpp"
#include "cucumber_cpp/library/util/ArgumentGroupToMessageGroup.hpp"
#include <list>
#include <string>
#include <variant>

namespace cucumber_cpp::library::support
{
    void MatchStepDefinitions(cucumber::messages::TestStep& testStep, const std::list<StepRegistry::Definition>& stepDefinitions, const std::string& text)
    {
        auto& stepDefinitionIds = testStep.stepDefinitionIds.has_value() ? *testStep.stepDefinitionIds : testStep.stepDefinitionIds.emplace();
        auto& stepMatchArgumentsLists = testStep.stepMatchArgumentsLists.has_value() ? *testStep.stepMatchArgumentsLists : testStep.stepMatchArgumentsLists.emplace();

        for (const auto& definition : stepDefinitions)
        {
            const auto match = std::visit(cucumber::cucumber_expressions::MatchVisitor{ text }, definition.matcher);
            if (!match.has_value())
            {
                continue;
            }

            stepDefinitionIds.push_back(definition.entry.id);
            auto& argumentList = stepMatchArgumentsLists.emplace_back();
            for (const auto& result : *match)
            {
                cucumber::messages::StepMatchArgument stepMatchArgument;
                stepMatchArgument.group = util::ArgumentGroupToMessageGroup(result.Group());
                if (!result.Name().empty())
                    stepMatchArgument.parameterTypeName = result.Name();
                argumentList.stepMatchArguments.push_back(stepMatchArgument);
            }
        }
    }
}
