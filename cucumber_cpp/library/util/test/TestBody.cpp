#include "cucumber_cpp/library/util/Body.hpp"
#include "cucumber_cpp/library/util/Duration.hpp"
#include "cucumber_cpp/library/util/TestStepResult.hpp"
#include "cucumber_cpp/library/util/TestStepResultStatus.hpp"
#include "fmt/format.h"
#include <cstdint>
#include <filesystem>
#include <functional>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace cucumber_cpp::library::util
{
    namespace
    {
        struct FunctionBody : Body
        {
            FunctionBody(TestStepResult& testStepResult, std::function<void()> function)
                : Body{ testStepResult }
                , function{ std::move(function) }
            {}

        private:
            void Execute(const ExecuteArgs& /* args */) override
            {
                function();
            }

            std::function<void()> function;
        };

        TestStepResult ExecuteBody(const std::function<void()>& function)
        {
            return ConstructAndExecute([&function](TestStepResult& testStepResult)
                {
                    return std::make_unique<FunctionBody>(testStepResult, function);
                });
        }

        std::string FailureLocation(std::string_view fileName, std::int32_t line)
        {
            return fmt::format("{}:{}: Failure\n", fileName, line);
        }

        struct BodyTest : testing::Test
        {
        private:
            StopWatchHighResolutionClock stopwatch;
        };
    }

    TEST_F(BodyTest, expect_failure_reports_file_name_and_line)
    {
        std::int32_t line = 0;
        const auto result = ExecuteBody([&line]
            {
                line = __LINE__ + 1;
                EXPECT_THAT(false, testing::IsTrue());
            });

        EXPECT_THAT(result, testing::AllOf(
                                testing::Field(&TestStepResult::status, testing::Eq(TestStepResultStatus::FAILED)),
                                testing::Field(&TestStepResult::message, testing::Optional(testing::HasSubstr(FailureLocation("TestBody.cpp", line))))));
    }

    TEST_F(BodyTest, assert_failure_reports_file_name_and_line)
    {
        std::int32_t line = 0;
        const auto result = ExecuteBody([&line]
            {
                line = __LINE__ + 1;
                ASSERT_THAT(false, testing::IsTrue());
            });

        EXPECT_THAT(result, testing::AllOf(
                                testing::Field(&TestStepResult::status, testing::Eq(TestStepResultStatus::FAILED)),
                                testing::Field(&TestStepResult::message, testing::Optional(testing::HasSubstr(FailureLocation("TestBody.cpp", line))))));
    }

    TEST_F(BodyTest, failure_location_is_relative_to_working_directory)
    {
        const auto fileName = (std::filesystem::current_path() / "directory" / "File.cpp").string();
        const auto result = ExecuteBody([&fileName]
            {
                ADD_FAILURE_AT(fileName.c_str(), 42);
            });

        EXPECT_THAT(result.message, testing::Optional(testing::StartsWith(FailureLocation((std::filesystem::path{ "directory" } / "File.cpp").string(), 42))));
    }

    TEST_F(BodyTest, failure_location_without_relative_path_keeps_file_name)
    {
        // Like a Linux __FILE__ in a cross-compiled Windows binary, a non-existing relative path has no path relative to the working directory
        const auto result = ExecuteBody([]
            {
                ADD_FAILURE_AT("non-existing/directory/File.cpp", 42);
            });

        EXPECT_THAT(result.message, testing::Optional(testing::StartsWith(FailureLocation("non-existing/directory/File.cpp", 42))));
    }
}
