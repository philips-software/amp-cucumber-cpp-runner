#include "cucumber_cpp/library/assemble/AssembleTestSuites.hpp"
#include "cucumber_cpp/library/support/HookRegistry.hpp"
#include "cucumber_cpp/library/support/StepRegistry.hpp"
#include "cucumber_cpp/library/support/SupportCodeLibrary.hpp"
#include "cucumber_cpp/library/support/Types.hpp"
#include "cucumber_cpp/library/support/UndefinedParameters.hpp"
#include "cucumber_cpp/library/util/Broadcaster.hpp"
#include "cucumber_cpp/library/util/HookData.hpp"
#include "cucumber_cpp/library/util/HookFactory.hpp"
#include <cucumber/cucumber-expressions/ParameterRegistry.hpp>
#include <cucumber/cucumber-expressions/SourceLocation.hpp>
#include <cucumber/gherkin/IdGenerator.hpp>
#include <cucumber/messages/Envelope.hpp>
#include <cucumber/messages/GherkinDocument.hpp>
#include <cucumber/messages/Pickle.hpp>
#include <cucumber/messages/TestCase.hpp>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <list>
#include <memory>
#include <string>
#include <vector>

namespace cucumber_cpp::library::assemble
{
    namespace
    {
        std::vector<std::string> HookIds(const cucumber::messages::TestCase& testCase)
        {
            std::vector<std::string> ids;
            ids.reserve(testCase.testSteps.size());
            for (const auto& testStep : testCase.testSteps)
            {
                ids.push_back(testStep.hookId.value_or("<not a hook>"));
            }

            return ids;
        }
    }

    TEST(AssembleTestSuites, BeforeHooksRunForwardAndAfterHooksRunInReverseRegardlessOfIdOrder)
    {
        cucumber::cucumber_expressions::ParameterRegistry parameterRegistry{ {} };
        support::UndefinedParameters undefinedParameters;
        support::StepRegistry stepRegistry{ parameterRegistry, undefinedParameters };
        support::HookRegistry hookRegistry;
        const support::SupportCodeLibrary supportCodeLibrary{ hookRegistry, stepRegistry, parameterRegistry, undefinedParameters };

        const auto sourceLocation = cucumber::cucumber_expressions::SourceLocation::current();
        std::list<support::HookEntry> entries;
        const auto registerHook = [&entries, &hookRegistry, &sourceLocation](const char* id, util::HookType type)
        {
            auto& entry = entries.emplace_back(type, support::Hook{}, util::HookFactory{}, sourceLocation);
            entry.id = id;
            hookRegistry.Register(entry);
        };
        registerHook("9", util::HookType::before);
        registerHook("10", util::HookType::before);
        registerHook("z-after", util::HookType::after);
        registerHook("a-after", util::HookType::after);

        auto pickle = std::make_shared<cucumber::messages::Pickle>();
        pickle->id = "pickle";
        auto document = std::make_shared<cucumber::messages::GherkinDocument>();
        document->uri = "feature.feature";
        const std::list<support::PickleSource> pickles{ { pickle, document, nullptr } };
        util::Broadcaster broadcaster;
        cucumber::gherkin::IdGenerator testStepIdGenerator;
        std::vector<cucumber::messages::TestCase> emittedTestCases;
        const auto onEvent = [&emittedTestCases](const cucumber::messages::Envelope& envelope)
        {
            if (envelope.testCase)
            {
                emittedTestCases.push_back(*envelope.testCase);
            }
        };
        const util::Listener listener{ broadcaster, onEvent };

        const auto suites = AssembleTestSuites(supportCodeLibrary, "run", broadcaster, pickles, testStepIdGenerator);

        EXPECT_THAT(HookIds(suites.front().testCases.front().testCase), testing::ElementsAre("9", "10", "a-after", "z-after"));
        ASSERT_THAT(emittedTestCases, testing::SizeIs(1));
        EXPECT_THAT(HookIds(emittedTestCases.front()), testing::ElementsAre("9", "10", "a-after", "z-after"));
    }
}
