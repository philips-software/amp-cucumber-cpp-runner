#include "cucumber_cpp/library/runtime/TestCaseRunner.hpp"
#include "cucumber_cpp/Steps.hpp"
#include "cucumber_cpp/library/support/HookRegistry.hpp"
#include "cucumber_cpp/library/support/StepRegistry.hpp"
#include "cucumber_cpp/library/support/SupportCodeLibrary.hpp"
#include "cucumber_cpp/library/support/UndefinedParameters.hpp"
#include "cucumber_cpp/library/util/Body.hpp"
#include "cucumber_cpp/library/util/Broadcaster.hpp"
#include "cucumber_cpp/library/util/Duration.hpp"
#include "cucumber_cpp/library/util/HookData.hpp"
#include "cucumber_cpp/library/util/Timestamp.hpp"
#include "gtest/gtest.h"
#include <cstddef>
#include <cucumber/cucumber-expressions/ParameterRegistry.hpp>
#include <cucumber/cucumber-expressions/SourceLocation.hpp>
#include <cucumber/gherkin/IdGenerator.hpp>
#include <cucumber/messages/Envelope.hpp>
#include <cucumber/messages/GherkinDocument.hpp>
#include <cucumber/messages/Pickle.hpp>
#include <cucumber/messages/PickleStep.hpp>
#include <cucumber/messages/StepMatchArgumentsList.hpp>
#include <cucumber/messages/TestCase.hpp>
#include <cucumber/messages/TestCaseFinished.hpp>
#include <cucumber/messages/TestCaseStarted.hpp>
#include <cucumber/messages/TestStep.hpp>
#include <cucumber/messages/TestStepResultStatus.hpp>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

namespace cucumber_cpp::library::runtime
{
    namespace
    {
        using Status = cucumber::messages::TestStepResultStatus;

        struct AttemptOutcomes
        {
            std::vector<Status> statuses;
            std::size_t executed{ 0 };
            bool afterScenarioHasError{ false };
        };

        cucumber::messages::TestStep MakeHookTestStep(const std::string& hookId, const std::string& id)
        {
            cucumber::messages::TestStep testStep{};
            testStep.hookId = hookId;
            testStep.id = id;
            return testStep;
        }

        cucumber::messages::TestStep MakePickleTestStep(const std::string& id, const std::string& pickleStepId, const std::vector<std::string>& stepDefinitionIds)
        {
            cucumber::messages::TestStep testStep{};
            testStep.id = id;
            testStep.pickleStepId = pickleStepId;
            testStep.stepDefinitionIds = stepDefinitionIds;
            return testStep;
        }

        cucumber::messages::PickleStep MakePickleStep(const std::string& id, const std::string& text)
        {
            cucumber::messages::PickleStep pickleStep{};
            pickleStep.id = id;
            pickleStep.text = text;
            return pickleStep;
        }

        HOOK_BEFORE_SCENARIO()
        {
            auto& outcomes = context.Get<AttemptOutcomes>();
            EXPECT_FALSE(context.Contains("attempt-local"));
            context.InsertAt("attempt-local", true);

            const auto status = outcomes.statuses.at(outcomes.executed++);
            if (status == Status::FAILED)
            {
                throw std::runtime_error{ "controlled failure" };
            }
            if (status == Status::PENDING)
            {
                throw util::StepPending{ "controlled pending", cucumber::cucumber_expressions::SourceLocation::current() };
            }
            if (status == Status::SKIPPED)
            {
                throw util::StepSkipped{ "controlled skip", cucumber::cucumber_expressions::SourceLocation::current() };
            }
        }

        HOOK_AFTER_SCENARIO()
        {
            context.Get<AttemptOutcomes>().afterScenarioHasError = hasError;
        }

        STEP("failing-test-step")
        {
            ASSERT_TRUE(false);
        }

        struct TestCaseRunnerTest : testing::Test
        {
        protected:
            void SetUp() override
            {
                suiteContext.InsertRef(outcomes);
                // This line needs to be executed before LoadHooks so that unique IDs per hook are generated
                support::DefinitionRegistration::Instance().LoadIds(idGenerator);
                hookRegistry.LoadHooks();
                for (const auto& id : hookRegistry.FindIds(util::HookType::before))
                {
                    testCase.testSteps.push_back(MakeHookTestStep(id, idGenerator->NextId()));
                }
                for (const auto& id : hookRegistry.FindIds(util::HookType::after))
                {
                    testCase.testSteps.push_back(MakeHookTestStep(id, idGenerator->NextId()));
                }
                stepRegistry.LoadSteps();
            }

        public:
            Status Run(std::size_t retries = 0, std::optional<std::size_t> repeat = std::nullopt, bool skip = false)
            {
                TestCaseRunner runner{ broadcaster, idGenerator, document, pickle, testCase, retries, skip, supportCode, suiteContext, repeat };
                return runner.Run();
            }

            void ExpectAttempts(std::size_t count)
            {
                ASSERT_EQ(started.size(), count);
                ASSERT_EQ(finished.size(), count);
                std::set<std::string> ids;
                for (std::size_t attempt = 0; attempt < count; ++attempt)
                {
                    const auto& start = started.at(attempt);
                    const auto& finish = finished.at(attempt);
                    EXPECT_EQ(std::make_tuple(start.attempt, start.testCaseId, finish.testCaseStartedId, finish.willBeRetried),
                        std::make_tuple(attempt, testCase.id, start.id, attempt + 1 < count));
                    ids.insert(start.id);
                }
                EXPECT_EQ(ids.size(), count);
            }

            cucumber::gherkin::IdGeneratorPtr idGenerator{ cucumber::gherkin::NewIdGenerator() };
            util::TimestampGeneratorSystemClock timestampGenerator;
            util::StopWatchHighResolutionClock stopwatch;
            util::Broadcaster broadcaster;
            cucumber::messages::GherkinDocument document;
            cucumber::messages::Pickle pickle;
            cucumber::messages::TestCase testCase{ "test-case" };
            cucumber::cucumber_expressions::ParameterRegistry parameterRegistry{ {} };
            support::UndefinedParameters undefinedParameters;
            support::HookRegistry hookRegistry{ idGenerator };
            support::StepRegistry stepRegistry{ parameterRegistry, undefinedParameters, idGenerator };
            support::SupportCodeLibrary supportCode{ hookRegistry, stepRegistry, parameterRegistry, undefinedParameters };
            context::Context suiteContext{ std::make_shared<context::ContextStorageFactoryImpl>() };
            AttemptOutcomes outcomes;
            std::vector<cucumber::messages::TestCaseStarted> started;
            std::vector<cucumber::messages::TestCaseFinished> finished;
            util::Listener listener{ broadcaster, [this](const cucumber::messages::Envelope& envelope)
                {
                    if (envelope.testCaseStarted)
                        started.push_back(*envelope.testCaseStarted);
                    if (envelope.testCaseFinished)
                        finished.push_back(*envelope.testCaseFinished);
                } };
        };
    }

    TEST_F(TestCaseRunnerTest, RepeatPassesExactlyThreeTimes)
    {
        outcomes.statuses = { Status::PASSED, Status::PASSED, Status::PASSED };
        EXPECT_EQ(Run(0, 3), Status::PASSED);
        EXPECT_EQ(outcomes.executed, 3);
        ExpectAttempts(3);
        EXPECT_FALSE(outcomes.afterScenarioHasError);
    }

    TEST_F(TestCaseRunnerTest, RepeatRetainsEarlyFailure)
    {
        outcomes.statuses = { Status::FAILED, Status::PASSED, Status::PASSED };
        EXPECT_EQ(Run(0, 3), Status::FAILED);
        EXPECT_EQ(outcomes.executed, 3);
        ExpectAttempts(3);
    }

    TEST_F(TestCaseRunnerTest, RepeatRetainsMiddleFailure)
    {
        outcomes.statuses = { Status::PASSED, Status::FAILED, Status::PASSED };
        EXPECT_EQ(Run(0, 3), Status::FAILED);
        ExpectAttempts(3);
    }

    TEST_F(TestCaseRunnerTest, RepeatRetainsFinalFailure)
    {
        outcomes.statuses = { Status::PASSED, Status::PASSED, Status::FAILED };
        EXPECT_EQ(Run(0, 3), Status::FAILED);
        ExpectAttempts(3);
    }

    TEST_F(TestCaseRunnerTest, RepeatAllFailuresExactlyThreeTimes)
    {
        outcomes.statuses = { Status::FAILED, Status::FAILED, Status::FAILED };
        EXPECT_EQ(Run(0, 3), Status::FAILED);
        ExpectAttempts(3);
    }

    TEST_F(TestCaseRunnerTest, RepeatPendingAndSkippedOutcomes)
    {
        outcomes.statuses = { Status::PENDING, Status::SKIPPED, Status::PASSED };
        EXPECT_EQ(Run(0, 3), Status::PENDING);
        ExpectAttempts(3);
    }

    TEST_F(TestCaseRunnerTest, RepeatUndefinedSteps)
    {
        testCase.testSteps = { MakePickleTestStep("step", "pickle-step", {}) };
        pickle.steps = { MakePickleStep("pickle-step", "undefined") };
        EXPECT_EQ(Run(0, 3), Status::UNDEFINED);
        ExpectAttempts(3);
    }

    TEST_F(TestCaseRunnerTest, RepeatAmbiguousSteps)
    {
        testCase.testSteps = { MakePickleTestStep("step", "pickle-step", { "first", "second" }) };
        pickle.steps = { MakePickleStep("pickle-step", "ambiguous") };
        EXPECT_EQ(Run(0, 3), Status::AMBIGUOUS);
        ExpectAttempts(3);
    }

    TEST_F(TestCaseRunnerTest, RetryRecoversOnFirstPass)
    {
        outcomes.statuses = { Status::FAILED, Status::PASSED };
        EXPECT_EQ(Run(5), Status::PASSED);
        ExpectAttempts(2);
    }

    TEST_F(TestCaseRunnerTest, RetryStopsAtLimit)
    {
        outcomes.statuses = { Status::FAILED, Status::FAILED, Status::FAILED };
        EXPECT_EQ(Run(2), Status::FAILED);
        ExpectAttempts(3);
    }

    TEST_F(TestCaseRunnerTest, RetryDoesNotRepeatPending)
    {
        outcomes.statuses = { Status::PENDING };
        EXPECT_EQ(Run(5), Status::PENDING);
        ExpectAttempts(1);
    }

    TEST_F(TestCaseRunnerTest, DefaultAndRepeatOneExecuteOnce)
    {
        outcomes.statuses = { Status::PASSED };
        EXPECT_EQ(Run(), Status::PASSED);
        ExpectAttempts(1);
    }

    TEST_F(TestCaseRunnerTest, ForcedSkipExecutesOnlyOneAttempt)
    {
        EXPECT_EQ(Run(0, 3, true), Status::SKIPPED);
        EXPECT_EQ(outcomes.executed, 0);
        ExpectAttempts(1);
    }

    TEST_F(TestCaseRunnerTest, UndefinedStepCausesAfterScenarioErrorFlagToBeSet)
    {
        testCase.testSteps = {};
        testCase.testSteps.push_back(MakePickleTestStep("step", "pickle-step", {}));
        for (const auto& id : hookRegistry.FindIds(util::HookType::after))
        {
            testCase.testSteps.push_back(MakeHookTestStep(id, idGenerator->NextId()));
        }

        pickle.steps = { MakePickleStep("pickle-step", "undefined") };
        EXPECT_EQ(Run(), Status::UNDEFINED);
        ExpectAttempts(1);
        EXPECT_TRUE(outcomes.afterScenarioHasError);
    }

    TEST_F(TestCaseRunnerTest, FailedStepCausesAfterScenarioErrorFlagToBeSet)
    {
        const auto stepDefinitions = stepRegistry.FindDefinitions("failing-test-step");

        testCase.testSteps = {};
        auto testStep = MakePickleTestStep("step", "pickle-step", stepDefinitions.first);
        testStep.stepMatchArgumentsLists = std::vector<cucumber::messages::StepMatchArgumentsList>{ {} };
        testCase.testSteps.push_back(testStep);
        for (const auto& id : hookRegistry.FindIds(util::HookType::after))
        {
            testCase.testSteps.push_back(MakeHookTestStep(id, idGenerator->NextId()));
        }

        pickle.steps = { MakePickleStep("pickle-step", "undefined") };
        EXPECT_EQ(Run(), Status::FAILED);
        ExpectAttempts(1);
        EXPECT_TRUE(outcomes.afterScenarioHasError);
    }

    TEST_F(TestCaseRunnerTest, RejectsInvalidRepeatConfiguration)
    {
        EXPECT_THROW(Run(0, 0), std::invalid_argument);
        EXPECT_THROW(Run(1, 3), std::invalid_argument);
        EXPECT_TRUE(started.empty());
    }
}
