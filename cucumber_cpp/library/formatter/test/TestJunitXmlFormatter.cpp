#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber/gherkin/IdGenerator.hpp"
#include "cucumber/messages/Envelope.hpp"
#include "cucumber/query/EnvelopeArchive.hpp"
#include "cucumber/query/NdjsonEnvelopeReader.hpp"
#include "cucumber_cpp/library/formatter/JunitXmlFormatter.hpp"
#include "cucumber_cpp/library/support/HookRegistry.hpp"
#include "cucumber_cpp/library/support/StepRegistry.hpp"
#include "cucumber_cpp/library/support/SupportCodeLibrary.hpp"
#include "cucumber_cpp/library/support/UndefinedParameters.hpp"
#include "cucumber_cpp/library/util/Broadcaster.hpp"
#include "nlohmann/json_fwd.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <ios>
#include <istream>
#include <iterator>
#include <memory>
#include <ostream>
#include <sstream>
#include <streambuf>
#include <string>
#include <vector>

namespace cucumber_cpp::library::formatter
{
    namespace
    {
        const std::filesystem::path testdataDirectory{ TESTDATA_DIR };

        std::vector<std::filesystem::path> EnumerateInputs()
        {
            std::vector<std::filesystem::path> inputs;

            for (const auto& entry : std::filesystem::directory_iterator{ testdataDirectory })
            {
                if (entry.is_regular_file() && entry.path().extension() == ".ndjson")
                {
                    inputs.push_back(entry.path());
                }
            }

            std::sort(inputs.begin(), inputs.end());
            return inputs;
        }

        std::string TestName(const testing::TestParamInfo<std::filesystem::path>& info)
        {
            auto name = info.param.stem().string();
            std::replace_if(name.begin(), name.end(), [](unsigned char c)
                {
                    return std::isalnum(c) == 0;
                },
                '_');
            return name;
        }

        std::string ReadFile(const std::filesystem::path& path)
        {
            std::ifstream stream{ path, std::ios::binary };
            return { std::istreambuf_iterator<char>{ stream }, std::istreambuf_iterator<char>{} };
        }

        // Accepts only the first bytes written to it, enough for the XML declaration; every write after that fails
        struct FixedSizeStreamBuffer : std::streambuf
        {
            FixedSizeStreamBuffer()
            {
                setp(storage.data(), std::next(storage.data(), capacity));
            }

        private:
            static constexpr std::ptrdiff_t capacity{ 32 };
            std::array<char, capacity> storage{};
        };

        void Format(std::istream& input, const nlohmann::json& formatOptions, std::ostream& output)
        {
            cucumber::cucumber_expressions::ParameterRegistry parameterRegistry{ {} };
            const auto idGenerator = std::make_shared<cucumber::gherkin::IdGenerator>();
            support::UndefinedParameters undefinedParameters;
            support::StepRegistry stepRegistry{ parameterRegistry, undefinedParameters, idGenerator };
            support::HookRegistry hookRegistry{ idGenerator };
            support::SupportCodeLibrary supportCodeLibrary{ hookRegistry, stepRegistry, parameterRegistry, undefinedParameters };

            util::Broadcaster broadcaster;
            const JunitXmlFormatter formatter{ supportCodeLibrary, broadcaster, formatOptions, output };

            cucumber::query::EnvelopeArchive archive;
            cucumber::query::LoadNdjson(archive, input, [&broadcaster](const cucumber::messages::Envelope& envelope)
                {
                    broadcaster.BroadcastEvent([&envelope](cucumber::messages::Envelope& target)
                        {
                            target = envelope;
                        });
                });
        }

        std::string Format(std::istream& input, const nlohmann::json& formatOptions)
        {
            std::ostringstream output;
            Format(input, formatOptions, output);
            return output.str();
        }

        std::string Format(const std::filesystem::path& input, const nlohmann::json& formatOptions)
        {
            std::ifstream inputStream{ input };
            return Format(inputStream, formatOptions);
        }

        std::string ReadLinesWithout(const std::filesystem::path& path, const std::string& excluded)
        {
            std::ifstream stream{ path };
            std::string result;
            for (std::string line; std::getline(stream, line);)
            {
                if (line.find(excluded) == std::string::npos)
                {
                    result += line + '\n';
                }
            }
            return result;
        }
    }

    struct TestJunitXmlFormatter : testing::TestWithParam<std::filesystem::path>
    {
        const std::filesystem::path expectedOutput{ std::filesystem::path{ GetParam() }.replace_extension(".xml") };
    };

    INSTANTIATE_TEST_SUITE_P(PrettyFormatterTestData, TestJunitXmlFormatter, testing::ValuesIn(EnumerateInputs()), TestName);

    TEST_P(TestJunitXmlFormatter, ProducesExpectedOutput)
    {
        ASSERT_THAT(std::filesystem::exists(expectedOutput), testing::IsTrue()) << expectedOutput;
        EXPECT_THAT(Format(GetParam(), nlohmann::json::object()), testing::StrEq(ReadFile(expectedOutput)));
    }

    TEST(TestJunitXmlFormatterOptions, AppliesEscapedSuiteNameAndTestClassName)
    {
        const auto formatOptions = nlohmann::json{ { "junit", { { "suite_name", "My \"suite\" & co" }, { "test_class_name", "<class>" } } } };

        EXPECT_THAT(Format(testdataDirectory / "minimal.ndjson", formatOptions), testing::StrEq("<?xml version=\"1.0\"?>\n"
                                                                                                "<testsuite name=\"My &quot;suite&quot; &amp; co\" time=\"0.00499999989\" tests=\"1\" skipped=\"0\" failures=\"0\" errors=\"0\" timestamp=\"1970-01-01T00:00:00Z\">\n"
                                                                                                "\t<testcase classname=\"&lt;class>\" name=\"minimal - cukes\" time=\"0.00300000003\">\n"
                                                                                                "\t\t<system-out><![CDATA[\n"
                                                                                                "Given I have 42 cukes in my belly...........................................passed\n"
                                                                                                "]]></system-out>\n"
                                                                                                "\t</testcase>\n"
                                                                                                "</testsuite>\n"));
    }

    TEST(TestJunitXmlFormatterOptions, WritesNothingWithoutTestRunFinished)
    {
        std::istringstream input{ ReadLinesWithout(testdataDirectory / "minimal.ndjson", R"("testRunFinished")") };
        ASSERT_THAT(input.str(), testing::Not(testing::IsEmpty()));

        EXPECT_THAT(Format(input, nlohmann::json::object()), testing::IsEmpty());
    }

    TEST(TestJunitXmlFormatterOutput, PassesOutputStreamFailureToCaller)
    {
        std::ifstream input{ testdataDirectory / "minimal.ndjson" };
        FixedSizeStreamBuffer buffer;
        std::ostream output{ &buffer };
        output.exceptions(std::ios_base::badbit);

        const auto format = [&input, &output]
        {
            Format(input, nlohmann::json::object(), output);
        };

        EXPECT_THAT(format, testing::Throws<std::ios_base::failure>());
    }
}
