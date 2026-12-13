#include "cucumber_cpp/library/util/HandleErrors.hpp"
#include "cucumber/gherkin/Demangle.hpp"
#include "cucumber/messages/TestStepResultStatus.hpp"
#include "cucumber_cpp/library/util/Body.hpp"
#include "cucumber_cpp/library/util/NestedTestCaseRunnerError.hpp"
#include "cucumber_cpp/library/util/TestException.hpp"
#include "cucumber_cpp/library/util/TestStepResult.hpp"
#include "cucumber_cpp/library/util/TestStepResultStatus.hpp"
#include "fmt/format.h"
#include <algorithm>
#include <exception>
#include <string>
#include <string_view>
#include <typeinfo>

namespace cucumber_cpp::library::util
{
    namespace
    {
        std::string TypeName(const std::exception& e)
        {
            return cucumber::gherkin::detail::Demangle(typeid(e).name()).get();
        }

        // A skip or pending after a failure, e.g. from TearDown, must not hide that failure
        void SetStatusUnlessFailed(TestStepResult& testStepResult, TestStepResultStatus status, std::string_view type, std::string_view message)
        {
            testStepResult.status = std::max(testStepResult.status, status);

            if (!message.empty())
            {
                AppendError(testStepResult, type, message);
            }
        }

        void AppendException(TestStepResult& testStepResult, std::string_view type, std::string_view message)
        {
            if (testStepResult.exception)
            {
                AppendError(testStepResult, type, fmt::format("\nDuring handling of the above exception, another exception occurred:\n\n{}: {}", type, message));
            }
            else
            {
                AppendError(testStepResult, type, message);
            }

            testStepResult.status = TestStepResultStatus::FAILED;
        }
    }

    void AppendError(TestStepResult& testStepResult, std::string_view type, std::string_view message)
    {
        if (testStepResult.exception)
        {
            testStepResult.exception->message = fmt::format("{}\n{}", testStepResult.exception->message.value_or(""), message);
        }
        else
        {
            testStepResult.exception = TestException{ std::string{ type }, std::string{ message } };
        }

        testStepResult.message = testStepResult.exception->message;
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
                const std::string_view type = e.status.exception ? e.status.exception->type : nonExceptionErrorType;
                const auto nestedStep = fmt::format(R"({0} {1} nested step: "* {2}")", offset, cucumber::messages::to_string(e.status.status), e.text);

                if (e.status.message.has_value())
                {
                    AppendError(testStepResult, type, fmt::format("{}\n{} {}", nestedStep, offset, e.status.message.value()));
                }
                else
                {
                    AppendError(testStepResult, type, nestedStep);
                }
            }
        }
        catch (const cucumber_cpp::library::util::StepSkipped& e)
        {
            SetStatusUnlessFailed(testStepResult, TestStepResultStatus::SKIPPED, TypeName(e), e.message);
        }
        catch (const StepPending& e)
        {
            SetStatusUnlessFailed(testStepResult, TestStepResultStatus::PENDING, TypeName(e), e.message);
        }
        catch ([[maybe_unused]] const FatalError& error)
        {
            testStepResult.status = TestStepResultStatus::FAILED;
        }
        catch (const std::exception& e)
        {
            AppendException(testStepResult, TypeName(e), e.what());
        }
        catch (...)
        {
            AppendException(testStepResult, "unknown", "unknown exception");
        }
    }
}
