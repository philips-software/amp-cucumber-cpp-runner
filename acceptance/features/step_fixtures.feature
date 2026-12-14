Feature: Handle custom step fixtures
    Background: Create feature file that calls step with custom fixture
        Given a file named "custom-step-fixtures.feature" with:
            """
Feature: Handle custom step fixtures
    Scenario: A scenario with a step with custom step fixture
        When a custom fixture is used
            """

    Scenario: Use a custom step fixture that does not assert
        Given a library named "steps" with:
            """
            #include "cucumber_cpp/Steps.hpp"
            #include "gmock/gmock.h"

            struct CustomFixture : cucumber_cpp::StepBase
            {
            using StepBase::StepBase;
            };

            WHEN_F(CustomFixture, "a custom fixture is used")
            {
            }
            """

        When I run cucumber-cpp-runner with "steps"
        Then it passes

    Scenario: Use custom step fixtures that does not assert
        Given a library named "steps" with:
            """
            #include "cucumber_cpp/Steps.hpp"
            #include "gmock/gmock.h"

            struct CustomFixture : cucumber_cpp::StepBase
            {
            using StepBase::StepBase;

            ~CustomFixture()
            {
            EXPECT_THAT(true, testing::IsFalse());
            }

            };

            WHEN_F(CustomFixture, "a custom fixture is used")
            {
            }
            """

        When I run cucumber-cpp-runner with "steps"
        Then it fails

    Scenario Outline: Use a custom step fixture that asserts in TearDown after a failing step
        Given a library named "steps" with:
            """
            #include "cucumber_cpp/Steps.hpp"
            #include "gmock/gmock.h"
            #include <stdexcept>

            struct CustomFixture : cucumber_cpp::StepBase
            {
            using StepBase::StepBase;

            void TearDown() override
            {
            ASSERT_THAT(true, testing::IsFalse()) << "assertion in TearDown";
            }
            };

            WHEN_F(CustomFixture, "a custom fixture is used")
            {
            <step>
            }
            """

        When I run cucumber-cpp-runner with "steps" and arguments:
            | --format                         |
            | summary                          |
            | message:messages.ndjson          |
            | --format-options                 |
            | { "summary": {"theme":"plain"} } |
            | --                               |
            | .                                |
        Then it fails
        And the output contains "1 scenario (1 failed)"
        And the output contains "<step failure>"
        And the output contains "assertion in TearDown"
        And the message file "messages.ndjson" mirrors each step message in its exception

        Examples:
            | step                                                          | step failure      |
            | ASSERT_THAT(true, testing::IsFalse()) << "assertion in step"; | assertion in step |
            | throw std::runtime_error{ "exception in step" };              | exception in step |

    Scenario Outline: A failing step stays failed when its TearDown is skipped or pending
        Given a library named "steps" with:
            """
            #include "cucumber_cpp/Steps.hpp"
            #include "gmock/gmock.h"
            #include <stdexcept>

            struct CustomFixture : cucumber_cpp::StepBase
            {
            using StepBase::StepBase;

            void TearDown() override
            {
            <call>("<call> in TearDown");
            }
            };

            WHEN_F(CustomFixture, "a custom fixture is used")
            {
            <step>
            }
            """

        When I run cucumber-cpp-runner with "steps" and arguments:
            | --format                         |
            | summary                          |
            | message:messages.ndjson          |
            | --format-options                 |
            | { "summary": {"theme":"plain"} } |
            | --                               |
            | .                                |
        Then it fails
        And the output contains "1 scenario (1 failed)"
        And the output contains "<step failure>"
        And the output contains "<call> in TearDown"
        And the message file "messages.ndjson" mirrors each step message in its exception

        Examples:
            | step                                                          | step failure      | call    |
            | ASSERT_THAT(true, testing::IsFalse()) << "assertion in step"; | assertion in step | Skipped |
            | ASSERT_THAT(true, testing::IsFalse()) << "assertion in step"; | assertion in step | Pending |
            | throw std::runtime_error{ "exception in step" };              | exception in step | Skipped |
            | throw std::runtime_error{ "exception in step" };              | exception in step | Pending |

    Scenario: A nested step failure in TearDown after a failing step is appended to the failure
        Given a library named "steps" with:
            """
            #include "cucumber_cpp/Steps.hpp"
            #include "gmock/gmock.h"

            struct CustomFixture : cucumber_cpp::StepBase
            {
            using StepBase::StepBase;

            void TearDown() override
            {
            Step("an undefined cleanup step");
            }
            };

            WHEN_F(CustomFixture, "a custom fixture is used")
            {
            ASSERT_THAT(true, testing::IsFalse()) << "assertion in step";
            }
            """

        When I run cucumber-cpp-runner with "steps" and arguments:
            | --format                         |
            | summary                          |
            | message:messages.ndjson          |
            | --format-options                 |
            | { "summary": {"theme":"plain"} } |
            | --                               |
            | .                                |
        Then it fails
        And the output contains "1 scenario (1 failed)"
        And the output contains "assertion in step"
        And the output contains:
            """
            UNDEFINED nested step: "* an undefined cleanup step"
            """
        And the message file "messages.ndjson" mirrors each step message in its exception

    Scenario Outline: An exception in TearDown after a failing step is chained to the failure
        Given a library named "steps" with:
            """
            #include "cucumber_cpp/Steps.hpp"
            #include "gmock/gmock.h"
            #include <stdexcept>

            struct CustomFixture : cucumber_cpp::StepBase
            {
            using StepBase::StepBase;

            void TearDown() override
            {
            <teardown>
            }
            };

            WHEN_F(CustomFixture, "a custom fixture is used")
            {
            <step>
            }
            """

        When I run cucumber-cpp-runner with "steps" and arguments:
            | --format                         |
            | summary                          |
            | message:messages.ndjson          |
            | --format-options                 |
            | { "summary": {"theme":"plain"} } |
            | --                               |
            | .                                |
        Then it fails
        And the output contains "1 scenario (1 failed)"
        And the output contains "<step failure>"
        And the output contains "During handling of the above exception, another exception occurred:"
        And the output contains "<teardown failure>"
        And the message file "messages.ndjson" mirrors each step message in its exception

        Examples:
            | step                                                          | step failure      | teardown                                           | teardown failure                        |
            | throw std::runtime_error{ "exception in step" };              | exception in step | throw std::logic_error{ "exception in TearDown" }; | std::logic_error: exception in TearDown |
            | ASSERT_THAT(true, testing::IsFalse()) << "assertion in step"; | assertion in step | throw std::logic_error{ "exception in TearDown" }; | std::logic_error: exception in TearDown |
            | throw std::runtime_error{ "exception in step" };              | exception in step | throw 42;                                          | unknown: unknown exception              |
