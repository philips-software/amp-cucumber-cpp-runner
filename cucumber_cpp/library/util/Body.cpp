#include "cucumber_cpp/library/util/Body.hpp"
#include "cucumber_cpp/library/util/Duration.hpp"
#include "cucumber_cpp/library/util/HandleErrors.hpp"
#include "cucumber_cpp/library/util/TestStepResult.hpp"
#include "cucumber_cpp/library/util/TestStepResultStatus.hpp"
#include "fmt/format.h"
#include "gtest/gtest-spi.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>

namespace cucumber_cpp::library::util
{
    namespace
    {
        std::string RelativeFileName(const char* fileName)
        {
            if (fileName == nullptr)
                return {};

            // relative() is empty when no relative path exists, e.g. a Linux __FILE__ against a Windows working directory
            auto relativeFileName = std::filesystem::relative(fileName, std::filesystem::current_path());
            if (relativeFileName.empty())
                return fileName;

            return relativeFileName.string();
        }
    }

    struct CucumberResultReporter : public testing::ScopedFakeTestPartResultReporter
    {
        explicit CucumberResultReporter(util::TestStepResult& testStepResult);

        void ReportTestPartResult(const testing::TestPartResult& testPartResult) override;

    private:
        util::TestStepResult& testStepResult;
    };

    CucumberResultReporter::CucumberResultReporter(util::TestStepResult& testStepResult)
        : testing::ScopedFakeTestPartResultReporter{ nullptr }
        , testStepResult{ testStepResult }
    {
    }

    void CucumberResultReporter::ReportTestPartResult(const testing::TestPartResult& testPartResult)
    {
        if (testPartResult.failed())
        {
            testStepResult.status = util::TestStepResultStatus::FAILED;

            AppendError(testStepResult, nonExceptionErrorType, fmt::format("{}:{}: Failure\n{}", RelativeFileName(testPartResult.file_name()), testPartResult.line_number(), testPartResult.message()));
        }

        if (testPartResult.fatally_failed())
            throw FatalError{ testPartResult.message() };
    }

    TestStepResult ConstructAndExecute(const BodyFactory& bodyFactory, const ExecuteArgs& args)
    {
        const auto startTime = Stopwatch::Instance().Start();
        TestStepResult testStepResult{};
        testStepResult.status = TestStepResultStatus::PASSED;

        try
        {
            bodyFactory(testStepResult)->Execute(args);
        }
        catch (...)
        {
            HandleErrors(testStepResult);
        }

        auto nanoseconds = Stopwatch::Instance().Duration(startTime);
        static constexpr std::size_t nanosecondsPerSecond = 1e9;
        testStepResult.duration.seconds = nanoseconds.count() / nanosecondsPerSecond;
        testStepResult.duration.nanos = nanoseconds.count() % nanosecondsPerSecond;

        return testStepResult;
    }

    Body::Body(TestStepResult& testStepResult)
        : reportListener{ std::make_unique<CucumberResultReporter>(testStepResult) }
    {}

    Body::~Body() = default;
}
