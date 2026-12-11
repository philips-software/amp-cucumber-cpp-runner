#include "cucumber_cpp/library/util/HandleErrors.hpp"
#include "cucumber/gherkin/Demangle.hpp"
#include "cucumber/messages/TestStepResultStatus.hpp"
#include "cucumber_cpp/library/util/Body.hpp"
#include "cucumber_cpp/library/util/NestedTestCaseRunnerError.hpp"
#include "cucumber_cpp/library/util/TestException.hpp"
#include "cucumber_cpp/library/util/TestStepResult.hpp"
#include "cucumber_cpp/library/util/TestStepResultStatus.hpp"
#include "fmt/format.h"
#include <exception>
#include <string>
#include <utility>

namespace cucumber_cpp::library::util
{
    namespace
    {
        // A skip or pending after a failure, e.g. from TearDown, must not hide that failure
        void SetStatusUnlessFailed(TestStepResult& testStepResult, TestStepResultStatus status, const std::string& message)
        {
            if (testStepResult.status != TestStepResultStatus::FAILED)
            {
                testStepResult.status = status;
                if (!message.empty())
                    testStepResult.message = message;
            }
            else if (!message.empty())
            {
                if (testStepResult.message)
                    testStepResult.message = fmt::format("{}\n{}", testStepResult.message.value(), message);
                else
                    testStepResult.message = message;
            }
        }

        void SetOrChainException(TestStepResult& testStepResult, TestException exception)
        {
            // Formatters show the exception message instead of the step message when both exist
            auto& failure = testStepResult.exception ? testStepResult.exception->message : testStepResult.message;

            if (testStepResult.status == TestStepResultStatus::FAILED && failure)
                failure = fmt::format("{}\n\nDuring handling of the above exception, another exception occurred:\n\n{}: {}", failure.value(), exception.type, exception.message.value_or(""));
            else
                testStepResult.exception = std::move(exception);

            testStepResult.status = TestStepResultStatus::FAILED;
        }
    }

    void HandleErrors(TestStepResult& testStepResult)
    {
        try
        {
            throw; // NOSONAR(cpp:S1039) - HandleErrors is always called from a catch(...) block, so an active exception is guaranteed
        }
        catch (const util::NestedTestCaseRunnerError& e)
        {
            testStepResult.status = TestStepResultStatus::FAILED;

            if (e.status.status != cucumber::messages::TestStepResultStatus::PASSED)
            {
                const auto offset = std::string(e.nesting, ' ');

                if (e.status.message.has_value())
                    testStepResult.message = fmt::format(R"({0} {1} nested step: "* {2}")"
                                                         "\n{0} {3}",
                        offset,
                        cucumber::messages::to_string(e.status.status),
                        e.text,
                        e.status.message.value());
                else
                    testStepResult.message = fmt::format(R"({0} {1} nested step: "* {2}")",
                        offset,
                        cucumber::messages::to_string(e.status.status),
                        e.text);
            }
        }
        catch (const cucumber_cpp::library::util::StepSkipped& e)
        {
            SetStatusUnlessFailed(testStepResult, TestStepResultStatus::SKIPPED, e.message);
        }
        catch (const StepPending& e)
        {
            SetStatusUnlessFailed(testStepResult, TestStepResultStatus::PENDING, e.message);
        }
        catch ([[maybe_unused]] const FatalError& error)
        {
            testStepResult.status = TestStepResultStatus::FAILED;
        }
        catch (const std::exception& e)
        {
            SetOrChainException(testStepResult, TestException{ cucumber::gherkin::detail::Demangle(typeid(e).name()).get(), e.what() });
        }
        catch (...)
        {
            SetOrChainException(testStepResult, TestException{ "unknown", "unknown exception" });
        }
    }
}
