#include "BaseCompatibility.hpp"
#include "cucumber_cpp/Steps.hpp"
#include "cucumber_cpp/library/Application.hpp"
#include "cucumber_cpp/library/util/Duration.hpp"
#include "cucumber_cpp/library/util/Timestamp.hpp"
#include "nlohmann/json.hpp"
#include "nlohmann/json_fwd.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <list>
#include <memory>
#include <regex>
#include <string>
#include <utility>
#include <vector>

namespace compatibility
{
    namespace
    {
        void RemoveIncompatibilities(nlohmann::json& json, const std::string& sourceDir, const std::string& featureDir)
        {
            for (auto jsonIter = json.begin(); jsonIter != json.end();)
            {
                const auto& key = jsonIter.key();
                auto& value = jsonIter.value();

                if (key == "exception" || key == "message" || key == "line" || key == "snippets")
                {
                    jsonIter = json.erase(jsonIter);
                }
                // Newer messages omit empty optional arrays, older ones emit them
                else if (key == "children" && value.is_array() && value.empty())
                {
                    jsonIter = json.erase(jsonIter);
                }
                else if (value.is_object())
                {
                    RemoveIncompatibilities(value, sourceDir, featureDir);
                    ++jsonIter;
                }
                else if (value.is_array())
                {
                    for (auto& element : value)
                        if (element.is_object())
                            RemoveIncompatibilities(element, sourceDir, featureDir);
                    ++jsonIter;
                }
                else if (key == "data")
                {
                    json.at(key) = std::regex_replace(json.at(key).get<std::string>(), std::regex(R"(\r\n)"), "\n");
                    ++jsonIter;
                }
                else if (key == "uri")
                {
                    auto uri = value.get<std::string>();

                    const auto& kitDir = std::filesystem::path{ uri }.extension() == ".feature" ? featureDir : sourceDir;
                    uri = std::regex_replace(uri, std::regex(R"(^samples\/[^\/]+)"), kitDir);
                    uri = std::regex_replace(uri, std::regex(R"(\.ts$)"), ".cpp");

                    std::filesystem::path path{ uri };
                    if (path.is_relative())
                        path = std::filesystem::path{ CCR_BINARY_DIR } / path;

                    json.at(key) = std::filesystem::canonical(path).string();

                    ++jsonIter;
                }
                else
                {
                    ++jsonIter;
                }
            }
        }

        std::list<nlohmann::json> LoadNdjson(const std::filesystem::path& path)
        {
            std::list<nlohmann::json> envelopes;
            std::ifstream ifs{ path };
            std::string line;

            while (std::getline(ifs, line))
            {
                if (line.empty())
                    continue;

                auto json = nlohmann::json::parse(line);

                if (json.contains("meta"))
                    continue;

                envelopes.emplace_back(std::move(json));
            }

            return envelopes;
        }

        void CompareEnvelopes(std::list<nlohmann::json>& actual, std::list<nlohmann::json>& expected, const std::string& sourceDir, const std::string& featureDir, const std::filesystem::path& kitDir)
        {
            for (auto& json : actual)
                RemoveIncompatibilities(json, sourceDir, featureDir);
            for (auto& json : expected)
                RemoveIncompatibilities(json, sourceDir, featureDir);

            // Write out normalized envelopes for debugging
            std::filesystem::create_directories(kitDir);
            {
                std::ofstream ofs{ kitDir / "actual.ndjson" };
                for (const auto& json : actual)
                    ofs << json.dump() << "\n";
            }
            {
                std::ofstream ofs{ kitDir / "expected.ndjson" };
                for (const auto& json : expected)
                    ofs << json.dump() << "\n";
            }

            EXPECT_THAT(actual.size(), testing::Eq(expected.size()));

            auto actualIter = actual.begin();
            auto expectedIter = expected.begin();

            while (actualIter != actual.end() && expectedIter != expected.end())
            {
                EXPECT_THAT(*actualIter, testing::Eq(*expectedIter));
                ++actualIter;
                ++expectedIter;
            }
        }

        struct StopwatchIncremental : cucumber_cpp::library::util::Stopwatch
        {
            virtual ~StopwatchIncremental() = default;

            std::chrono::high_resolution_clock::time_point Start() override
            {
                return {};
            }

            std::chrono::nanoseconds Duration([[maybe_unused]] std::chrono::high_resolution_clock::time_point timePoint) override
            {
                return current;
            }

            std::chrono::nanoseconds current{ std::chrono::milliseconds{ 1 } };
        };

        struct TimestampGeneratorIncremental : cucumber_cpp::library::util::TimestampGenerator
        {
            virtual ~TimestampGeneratorIncremental() = default;

            std::chrono::milliseconds Now() override
            {
                return current++;
            }

            std::chrono::milliseconds current{ 0 };
        };
    }

    void RunDevkit(const KitInfo& kit)
    {
        const auto actualNdjsonPath = kit.sourceDir / "actual_run.ndjson";

        // Build CLI args: program name, --load <plugin>, --format message:<output>, extra args, -- <feature-dir>
        std::vector<std::string> argStrings;
        argStrings.emplace_back("compatibility.test");
        argStrings.emplace_back("--load");
        argStrings.emplace_back(kit.pluginPath.string());
        argStrings.emplace_back("--format");
        argStrings.emplace_back("pretty");
        argStrings.emplace_back("message:" + actualNdjsonPath.string());

        for (const auto& arg : kit.extraArgs)
            argStrings.emplace_back(arg);

        argStrings.emplace_back("--no-recursive");
        argStrings.emplace_back(kit.featureDir.string());

        std::vector<const char*> argv;
        argv.reserve(argStrings.size());
        for (const auto& s : argStrings)
            argv.push_back(s.c_str());

        {
            cucumber_cpp::library::Application app{
                std::make_shared<cucumber_cpp::library::context::ContextStorageFactoryImpl>(), false,
                std::make_unique<StopwatchIncremental>(),
                std::make_unique<TimestampGeneratorIncremental>()
            };
            static_cast<void>(app.Run(static_cast<int>(argv.size()), argv.data()));
        }

        auto actualEnvelopes = LoadNdjson(actualNdjsonPath);
        auto expectedEnvelopes = LoadNdjson(kit.ndjsonFile);

        CompareEnvelopes(actualEnvelopes, expectedEnvelopes, kit.sourceDir.string(), kit.featureDir.string(), kit.buildDir);

        std::filesystem::remove(actualNdjsonPath);
    }
}
