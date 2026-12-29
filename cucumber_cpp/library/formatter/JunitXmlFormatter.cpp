#include "cucumber_cpp/library/formatter/JunitXmlFormatter.hpp"
#include "cucumber/messages/Duration.hpp"
#include "cucumber/messages/Envelope.hpp"
#include "cucumber/messages/PickleStep.hpp"
#include "cucumber/messages/Step.hpp"
#include "cucumber/messages/TestCaseStarted.hpp"
#include "cucumber/messages/TestStepResultStatus.hpp"
#include "cucumber/query/NamingStrategy.hpp"
#include "cucumber/query/Query.hpp"
#include "cucumber_cpp/library/util/Duration.hpp"
#include "cucumber_cpp/library/util/Timestamp.hpp"
#include "cucumber_cpp/library/util/Trim.hpp"
#include "cucumber_cpp/library/xml/XmlElement.hpp"
#include "fmt/format.h"
#include "fmt/ranges.h"
#include "nlohmann/json.hpp"
#include "nlohmann/json_fwd.hpp"
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <list>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace cucumber_cpp::library::formatter
{
    namespace
    {
        enum class FailureKind : std::uint8_t
        {
            failure,
            skipped,
        };

        struct ReportFailure
        {
            FailureKind kind;
            std::optional<std::string> type;
            std::optional<std::string> message;
            std::optional<std::string> stack;
        };

        struct ReportTestCase
        {
            std::string classname;
            std::string name;
            std::int64_t time;
            std::optional<ReportFailure> failure;
            std::string output;
        };

        struct ReportSuite
        {
            std::int64_t time;
            std::size_t tests;
            std::size_t skipped;
            std::size_t failures;
            std::size_t errors;
            std::list<ReportTestCase> testCases;
            std::optional<std::string> timestamp;
        };

        std::optional<ReportFailure> MakeFailure(const cucumber::query::Query& query, const cucumber::messages::TestCaseStarted& testCaseStarted)
        {
            const auto* result = query.FindMostSevereTestStepResultBy(testCaseStarted);
            if (result == nullptr || result->status == cucumber::messages::TestStepResultStatus::PASSED)
            {
                return std::nullopt;
            }

            const auto* testStepResultStatus = result;

            return ReportFailure{
                testStepResultStatus->status == cucumber::messages::TestStepResultStatus::SKIPPED ? FailureKind::skipped : FailureKind::failure,
                testStepResultStatus->exception ? std::make_optional(testStepResultStatus->exception->type) : std::nullopt,
                testStepResultStatus->exception ? testStepResultStatus->exception->message : std::nullopt,
                testStepResultStatus->exception && testStepResultStatus->exception->stackTrace ? testStepResultStatus->exception->stackTrace : testStepResultStatus->message,
            };
        }

        std::string FormatStep(const cucumber::messages::Step& gherkinStep, const cucumber::messages::PickleStep& pickleStep, cucumber::messages::TestStepResultStatus status)
        {
            auto statusString = std::string{ cucumber::messages::to_string(status) };
            std::transform(statusString.begin(), statusString.end(), statusString.begin(), [](unsigned char c)
                {
                    return std::tolower(c);
                });

            return fmt::format("{:.<76}{}", util::Trim(gherkinStep.keyword) + " " + util::Trim(pickleStep.text), statusString);
        }

        std::string MakeOutput(const cucumber::query::Query& query, const cucumber::messages::TestCaseStarted& testCaseStarted)
        {
            const auto testStepFinishedAndTestStep = query.FindTestStepFinishedAndTestStepBy(testCaseStarted);

            std::vector<std::string> output;
            for (const cucumber::query::TestStepFinishedAndTestStep& pair : testStepFinishedAndTestStep)
            {
                if (pair.testStep->pickleStepId.has_value())
                {
                    const auto* pickleStep = query.FindPickleStepBy(*pair.testStep);
                    const auto* gherkinStep = query.FindStepBy(*pickleStep);
                    output.push_back(FormatStep(*gherkinStep, *pickleStep, pair.testStepFinished->testStepResult.status));
                }
            }

            return fmt::format("\n{}\n", fmt::join(output, "\n"));
        }

        std::list<ReportTestCase> MakeTestCases(const cucumber::query::Query& query, const std::optional<std::string>& testClassName)
        {
            std::list<ReportTestCase> testCases;

            const auto namingStrategy = cucumber::query::CreateNamingStrategy(cucumber::query::NamingStrategyLength::longName);

            const auto allTestCaseStarted = query.FindAllTestCaseStarted();
            for (const auto& testCaseStarted : allTestCaseStarted)
            {
                const auto* pickle = query.FindPickleBy(testCaseStarted);
                const auto lineageAndPickle = query.FindLineageBy(testCaseStarted);
                if (!lineageAndPickle.has_value())
                {
                    throw std::bad_optional_access{};
                }

                const auto& lineage = *lineageAndPickle->lineage;
                const auto durationOpt = query.FindTestCaseDurationBy(testCaseStarted);

                testCases.push_back(ReportTestCase{
                    testClassName.value_or((lineage.feature != nullptr) ? lineage.feature->name : pickle->uri),
                    namingStrategy->Reduce(lineage, *pickle),
                    util::DurationToMilliseconds(durationOpt.value_or(cucumber::messages::Duration{})).count(),
                    MakeFailure(query, testCaseStarted),
                    MakeOutput(query, testCaseStarted),
                });
            }

            return testCases;
        }

        ReportSuite MakeReport(const cucumber::query::Query& query, const std::optional<std::string>& testClassName)
        {
            const auto statuses = query.CountMostSevereTestStepResultStatus();
            const auto count = [&statuses](cucumber::messages::TestStepResultStatus status)
            {
                const auto it = statuses.find(status);
                return it != statuses.end() ? it->second : std::size_t{ 0 };
            };

            const auto testRunDuration = query.FindTestRunDuration();
            const auto* testRunStarted = query.FindTestRunStarted();

            ReportSuite report{};
            report.time = util::DurationToMilliseconds(testRunDuration.value_or(cucumber::messages::Duration{})).count();
            report.tests = query.CountTestCasesStarted();
            report.skipped = count(cucumber::messages::TestStepResultStatus::SKIPPED);
            report.failures = count(cucumber::messages::TestStepResultStatus::UNKNOWN) +
                              count(cucumber::messages::TestStepResultStatus::PENDING) +
                              count(cucumber::messages::TestStepResultStatus::UNDEFINED) +
                              count(cucumber::messages::TestStepResultStatus::AMBIGUOUS) +
                              count(cucumber::messages::TestStepResultStatus::FAILED);
            report.errors = 0;
            report.testCases = MakeTestCases(query, testClassName);
            report.timestamp = testRunStarted != nullptr ? std::make_optional(util::MakeIso8601Timestamp(testRunStarted->timestamp)) : std::nullopt;
            return report;
        }

        void AddTestSuiteAttributes(const ReportSuite& report, const std::string& suiteName, xml::XmlElement& testSuiteElement)
        {
            testSuiteElement
                .Attribute("name", suiteName)
                .Attribute("time", static_cast<float>(report.time) / 1000.0F)
                .Attribute("tests", static_cast<std::uint64_t>(report.tests))
                .Attribute("skipped", static_cast<std::uint64_t>(report.skipped))
                .Attribute("failures", static_cast<std::uint64_t>(report.failures))
                .Attribute("errors", static_cast<std::uint64_t>(report.errors));
        }

        void AddTimestamp(const ReportSuite& report, xml::XmlElement& testSuiteElement)
        {
            if (report.timestamp)
            {
                testSuiteElement.Attribute("timestamp", *report.timestamp);
            }
        }

        void AddFailure(const ReportTestCase& testCase, xml::XmlElement& testCaseElement)
        {
            if (testCase.failure)
            {
                auto& failureElement = testCaseElement.Child(testCase.failure->kind == FailureKind::failure ? "failure" : "skipped");

                if (testCase.failure->kind == FailureKind::failure && testCase.failure->type)
                {
                    failureElement.Attribute("type", *testCase.failure->type);
                }

                if (testCase.failure->message)
                {
                    failureElement.Attribute("message", *testCase.failure->message);
                }

                if (testCase.failure->stack)
                {
                    failureElement.CData(*testCase.failure->stack);
                }
            }
        }

        void AddSystemOut(const ReportTestCase& testCase, xml::XmlElement& testCaseElement)
        {
            if (!testCase.output.empty())
            {
                testCaseElement.Child("system-out").CData(testCase.output);
            }
        }

        void AddTestCases(const ReportSuite& report, xml::XmlElement& testSuiteElement)
        {
            for (const auto& testCase : report.testCases)
            {
                auto& testCaseElement = testSuiteElement.Child("testcase");
                testCaseElement
                    .Attribute("classname", testCase.classname)
                    .Attribute("name", testCase.name)
                    .Attribute("time", static_cast<float>(testCase.time) / 1000.0F);

                AddFailure(testCase, testCaseElement);
                AddSystemOut(testCase, testCaseElement);
            }
        }
    }

    JunitXmlFormatter::Options::Options(const nlohmann::json& formatOptions)
        : suiteName{ formatOptions.value("suite_name", "Cucumber") }
        , testClassName{ formatOptions.contains("test_class_name") ? std::make_optional(formatOptions.at("test_class_name").get<std::string>()) : std::nullopt }
    {
    }

    void JunitXmlFormatter::OnEnvelope(const cucumber::messages::Envelope& envelope)
    {
        if (envelope.testRunFinished)
        {
            HandleTestRunFinished();
        }
    }

    void JunitXmlFormatter::HandleTestRunFinished()
    {
        const auto& report = MakeReport(query, options.testClassName);

        xml::XmlElement testSuiteElement{ "testsuite" };

        AddTestSuiteAttributes(report, options.suiteName, testSuiteElement);

        AddTimestamp(report, testSuiteElement);

        AddTestCases(report, testSuiteElement);

        outputStream << testSuiteElement;
    }
}
