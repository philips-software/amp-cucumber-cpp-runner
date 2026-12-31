#include "cucumber_cpp/CucumberCpp.hpp"
#include "cucumber_cpp/Steps.hpp"
#include "cucumber_cpp/library/Application.hpp"
#include "cucumber_cpp/library/engine/test_helper/TemporaryFile.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <CLI/Error.hpp>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <memory>
#include <string>
#include <type_traits>

namespace cucumber_cpp::library
{
    namespace
    {
        struct TestApplication : testing::Test
        {};

        template<std::size_t S>
        std::string RunWithArgs(const std::array<const char*, S>& args, int expectedExitCode)
        {
            testing::internal::CaptureStdout();

            const auto exitCode = Application{ std::make_shared<context::ContextStorageFactoryImpl>(), false }.Run(args.size(), args.data());

            const auto capturedStdout = testing::internal::GetCapturedStdout();

            EXPECT_THAT(exitCode, testing::Eq(expectedExitCode));

            return capturedStdout;
        }
    }

    TEST_F(TestApplication, Construct)
    {
    }

    TEST_F(TestApplication, InvalidArgument)
    {

        const std::array args{ "application", "--doesntexist" };

        RunWithArgs(args, static_cast<std::underlying_type_t<CLI::ExitCodes>>(CLI::ExitCodes::ExtrasError));
    }

    TEST_F(TestApplication, DryRunFeatureFile)
    {
        auto tmp = engine::test_helper::TemporaryFile{ "tmpfile.feature" };
        const auto path = tmp.Path().string();

        tmp << "Feature: Test feature\n"
               "  Rule: Test rule\n"
               "    Scenario: Test scenario1\n"
               "      Given 5 and 5 are equal\n";

        const std::array args{ "application", "--format-options", R"({ "summary": {"theme":"plain"} })", "--dry-run", path.c_str() };

        std::string stdoutString = RunWithArgs(args, static_cast<std::underlying_type_t<CLI::ExitCodes>>(CLI::ExitCodes::Success));

        EXPECT_THAT(stdoutString, testing::HasSubstr("1 scenario (1 skipped)"));
        EXPECT_THAT(stdoutString, testing::HasSubstr("1 step (1 skipped)"));
    }

    TEST_F(TestApplication, RunFeatureFile)
    {
        auto tmp = engine::test_helper::TemporaryFile{ "tmpfile.feature" };
        const auto path = tmp.Path().string();

        tmp << "Feature: Test feature\n"
               "  Rule: Test rule\n"
               "    Scenario: Test scenario1\n"
               "      Given 5 and 5 are equal\n";

        const std::array args{ "application", "--format-options", R"({ "summary": {"theme":"plain"} })", path.c_str() };

        std::string stdoutString = RunWithArgs(args, static_cast<std::underlying_type_t<CLI::ExitCodes>>(CLI::ExitCodes::Success));

        EXPECT_THAT(stdoutString, testing::HasSubstr("1 scenario (1 passed)"));
        EXPECT_THAT(stdoutString, testing::HasSubstr("1 step (1 passed)"));
    }

    TEST_F(TestApplication, AcceptsSlashPrefixedPathAfterMultiValueOption)
    {
        const std::array args{ "application", "--format-options", R"({ "summary": {"theme":"plain"} })", "--format", "summary", "--", "/nonexistent-ccr-dir" };

        RunWithArgs(args, static_cast<std::underlying_type_t<CLI::ExitCodes>>(CLI::ExitCodes::Success));
    }

    TEST_F(TestApplication, ListScenariosPrintsUniqueNames)
    {
        auto tmp = engine::test_helper::TemporaryFile{ "tmpfile.feature" };
        const auto path = tmp.Path().string();

        tmp << "Feature: Test feature\n"
               "  Scenario: Test scenario\n"
               "    Given 5 and 5 are equal\n"
               "  Scenario: Test scenario\n"
               "    Given 5 and 6 are equal\n";

        const std::array args{ "application", "--list-scenarios", path.c_str() };

        std::string stdoutString = RunWithArgs(args, static_cast<std::underlying_type_t<CLI::ExitCodes>>(CLI::ExitCodes::Success));

        EXPECT_THAT(stdoutString, testing::StrEq("Test feature.Test scenario\t" + path + ":2\n" +
                                                 "Test feature.Test scenario.#2\t" + path + ":4\n"));
    }

    TEST_F(TestApplication, ListScenariosFailsOnParseError)
    {
        auto tmp = engine::test_helper::TemporaryFile{ "tmpfile.feature" };
        const auto path = tmp.Path().string();

        tmp << "Feature: Test feature\n"
               "  Scenario: Test scenario\n"
               "    Given 5 and 5 are equal\n"
               "  This is not gherkin\n";

        const std::array args{ "application", "--list-scenarios", path.c_str() };

        testing::internal::CaptureStderr();
        std::string stdoutString = RunWithArgs(args, EXIT_FAILURE);
        const auto stderrString = testing::internal::GetCapturedStderr();

        EXPECT_THAT(stdoutString, testing::IsEmpty());
        EXPECT_THAT(stderrString, testing::HasSubstr("Parse error in"));
    }

    TEST_F(TestApplication, NameSelectsFirstOfDuplicateScenarios)
    {
        auto tmp = engine::test_helper::TemporaryFile{ "tmpfile.feature" };
        const auto path = tmp.Path().string();

        tmp << "Feature: Test feature\n"
               "  Scenario: Test scenario\n"
               "    Given 5 and 5 are equal\n"
               "  Scenario: Test scenario\n"
               "    When I throw an exception\n";

        const std::array args{ "application", "--format-options", R"({ "summary": {"theme":"plain"} })", "--name", R"(^Test feature\.Test scenario$)", "--", path.c_str() };

        std::string stdoutString = RunWithArgs(args, static_cast<std::underlying_type_t<CLI::ExitCodes>>(CLI::ExitCodes::Success));

        EXPECT_THAT(stdoutString, testing::HasSubstr("1 scenario (1 passed)"));
    }

    TEST_F(TestApplication, NameSelectsSecondOfDuplicateScenarios)
    {
        auto tmp = engine::test_helper::TemporaryFile{ "tmpfile.feature" };
        const auto path = tmp.Path().string();

        tmp << "Feature: Test feature\n"
               "  Scenario: Test scenario\n"
               "    Given 5 and 5 are equal\n"
               "  Scenario: Test scenario\n"
               "    When I throw an exception\n";

        const std::array args{ "application", "--format-options", R"({ "summary": {"theme":"plain"} })", "--name", R"(^Test feature\.Test scenario\.#2$)", "--", path.c_str() };

        std::string stdoutString = RunWithArgs(args, EXIT_FAILURE);

        EXPECT_THAT(stdoutString, testing::HasSubstr("1 scenario (1 failed)"));
    }

    TEST_F(TestApplication, NameSelectsDuplicatesInReverseOrder)
    {
        auto tmp = engine::test_helper::TemporaryFile{ "tmpfile.feature" };
        const auto path = tmp.Path().string();

        tmp << "Feature: Test feature\n"
               "  Scenario: Test scenario\n"
               "    Given 5 and 5 are equal\n"
               "  Scenario: Test scenario\n"
               "    When I throw an exception\n";

        const std::array args{ "application", "--format-options", R"({ "summary": {"theme":"plain"} })", "--order", "reverse", "--name", R"(^Test feature\.Test scenario$)", "--", path.c_str() };

        std::string stdoutString = RunWithArgs(args, static_cast<std::underlying_type_t<CLI::ExitCodes>>(CLI::ExitCodes::Success));

        EXPECT_THAT(stdoutString, testing::HasSubstr("1 scenario (1 passed)"));
    }

    TEST_F(TestApplication, NameMatchesScenarioName)
    {
        auto tmp = engine::test_helper::TemporaryFile{ "tmpfile.feature" };
        const auto path = tmp.Path().string();

        tmp << "Feature: Test feature\n"
               "  Scenario: Test scenario\n"
               "    Given 5 and 5 are equal\n"
               "  Scenario: Test scenario\n"
               "    Given 5 and 5 are equal\n"
               "  Scenario: Other scenario\n"
               "    When I throw an exception\n";

        const std::array args{ "application", "--format-options", R"({ "summary": {"theme":"plain"} })", "--name", "^Test scenario$", "--", path.c_str() };

        std::string stdoutString = RunWithArgs(args, static_cast<std::underlying_type_t<CLI::ExitCodes>>(CLI::ExitCodes::Success));

        EXPECT_THAT(stdoutString, testing::HasSubstr("2 scenarios (2 passed)"));
    }

    TEST_F(TestApplication, InvalidNameRegexFails)
    {
        auto tmp = engine::test_helper::TemporaryFile{ "tmpfile.feature" };
        const auto path = tmp.Path().string();

        tmp << "Feature: Test feature\n"
               "  Scenario: Test scenario\n"
               "    Given 5 and 5 are equal\n";

        const std::array args{ "application", "--format-options", R"({ "summary": {"theme":"plain"} })", "--name", "[", "--", path.c_str() };

        testing::internal::CaptureStderr();
        std::string stdoutString = RunWithArgs(args, EXIT_FAILURE);
        const auto stderrString = testing::internal::GetCapturedStderr();

        EXPECT_THAT(stdoutString, testing::Not(testing::HasSubstr("1 scenario")));
        EXPECT_THAT(stderrString, testing::HasSubstr("Invalid regex pattern '['"));
    }

    TEST_F(TestApplication, ExposeParameterRegistration)
    {
        EXPECT_THAT(&Application{}.ParameterRegistration(), testing::NotNull());
    }

    TEST_F(TestApplication, RepeatAndRetryAreMutuallyExclusive)
    {
        RunWithArgs(std::array{ "application", "--repeat", "3", "--retry", "2" }, static_cast<int>(CLI::ExitCodes::ExcludesError));
        RunWithArgs(std::array{ "application", "--retry", "0", "--repeat", "1" }, static_cast<int>(CLI::ExitCodes::ExcludesError));
    }

    TEST_F(TestApplication, RepeatRequiresPositiveInteger)
    {
        RunWithArgs(std::array{ "application", "--repeat", "0" }, static_cast<int>(CLI::ExitCodes::ValidationError));
        RunWithArgs(std::array{ "application", "--repeat", "-1" }, static_cast<int>(CLI::ExitCodes::ValidationError));
        RunWithArgs(std::array{ "application", "--repeat", "invalid" }, static_cast<int>(CLI::ExitCodes::ValidationError));
    }

    TEST_F(TestApplication, RepeatTagFilterRequiresRepeat)
    {
        RunWithArgs(std::array{ "application", "--repeat-tag-filter", "@repeat" }, static_cast<int>(CLI::ExitCodes::RequiresError));
    }

    TEST_F(TestApplication, ConfigRepeatConflictsWithCommandLineRetry)
    {
        auto config = engine::test_helper::TemporaryFile{ "repeat.toml" };
        config << "repeat=3\n";
        const auto path = config.Path().string();
        RunWithArgs(std::array{ "application", "--config", path.c_str(), "--retry", "0" }, static_cast<int>(CLI::ExitCodes::ExcludesError));
    }

    TEST_F(TestApplication, ConfigRetryConflictsWithCommandLineRepeat)
    {
        auto config = engine::test_helper::TemporaryFile{ "retry.toml" };
        config << "retry=0\n";
        const auto path = config.Path().string();
        RunWithArgs(std::array{ "application", "--config", path.c_str(), "--repeat", "1" }, static_cast<int>(CLI::ExitCodes::ExcludesError));
    }

    TEST_F(TestApplication, LanguageOptionSetsDefaultLanguage)
    {
        auto tmp = engine::test_helper::TemporaryFile{ "language-default.feature" };
        const auto path = tmp.Path().string();

        tmp << "Funktion: Deutsche Funktion\n"
               "  Szenario: Deutsches Szenario\n"
               "    Angenommen 5 und 5 sind gleich\n";

        const std::array args{ "application", "--language", "de", "--list-scenarios", path.c_str() };

        EXPECT_THAT(RunWithArgs(args, EXIT_SUCCESS), testing::StrEq("Deutsche Funktion.Deutsches Szenario\t" + path + ":2\n"));
    }

    TEST_F(TestApplication, LanguageRunsFeatureAndPreservesExplicitOverrides)
    {
        auto german = engine::test_helper::TemporaryFile{ "language-a-german.feature" };
        auto english = engine::test_helper::TemporaryFile{ "language-b-english.feature" };
        const auto germanPath = german.Path().string();
        const auto englishPath = english.Path().string();

        german << "Funktion: Deutsche Funktion\n"
                  "  Szenario: Deutsches Szenario\n"
                  "    Angenommen unknown step\n";
        english << "# language: en\n"
                   "Feature: English feature\n"
                   "  Scenario: English scenario\n"
                   "    Given 5 and 5 are equal\n";

        const std::array dryRun{ "application", "--language", "de", "--dry-run", germanPath.c_str(), englishPath.c_str() };
        EXPECT_THAT(RunWithArgs(dryRun, EXIT_SUCCESS), testing::HasSubstr("2 scenarios"));

        const std::array list{ "application", "--language", "de", "--list-scenarios", germanPath.c_str(), englishPath.c_str() };
        EXPECT_THAT(RunWithArgs(list, EXIT_SUCCESS),
            testing::StrEq("Deutsche Funktion.Deutsches Szenario\t" + germanPath + ":2\n" +
                           "English feature.English scenario\t" + englishPath + ":3\n"));
    }

    TEST_F(TestApplication, LanguageOfOneFeatureDoesNotAffectFollowingFeatures)
    {
        auto german = engine::test_helper::TemporaryFile{ "language-a-explicit.feature" };
        auto english = engine::test_helper::TemporaryFile{ "language-b-default.feature" };
        const auto germanPath = german.Path().string();
        const auto englishPath = english.Path().string();

        german << "# language: de\n"
                  "Funktion: Deutsche Funktion\n"
                  "  Szenario: Deutsches Szenario\n"
                  "    Angenommen unknown step\n";
        english << "Feature: English feature\n"
                   "  Scenario: English scenario\n"
                   "    Given 5 and 5 are equal\n";

        const std::array args{ "application", "--list-scenarios", germanPath.c_str(), englishPath.c_str() };

        EXPECT_THAT(RunWithArgs(args, EXIT_SUCCESS),
            testing::StrEq("Deutsche Funktion.Deutsches Szenario\t" + germanPath + ":3\n" +
                           "English feature.English scenario\t" + englishPath + ":2\n"));
    }

    TEST_F(TestApplication, LanguageCanBeSetInConfigFile)
    {
        auto config = engine::test_helper::TemporaryFile{ "language.toml" };
        config << "language = \"fr\"\n";
        const auto configPath = config.Path().string();

        auto tmp = engine::test_helper::TemporaryFile{ "language-config.feature" };
        const auto path = tmp.Path().string();
        tmp << "Fonctionnalité: Fonction française\n"
               "  Scénario: Scénario français\n"
               "    Soit une étape\n";

        const std::array args{ "application", "--config", configPath.c_str(), "--list-scenarios", path.c_str() };

        EXPECT_THAT(RunWithArgs(args, EXIT_SUCCESS), testing::StrEq("Fonction française.Scénario français\t" + path + ":2\n"));
    }

    TEST_F(TestApplication, LanguageRejectsUnknownLanguage)
    {
        auto tmp = engine::test_helper::TemporaryFile{ "language-invalid.feature" };
        const auto path = tmp.Path().string();
        tmp << "Feature: English feature\n"
               "  Scenario: English scenario\n";

        for (const auto* language : { "", "unknown", "DE", "en\nFeature: injected", " en " })
        {
            // Use the equals form so CLI11 receives an empty value as an option value.
            const auto option = std::string{ "--language=" } + language;
            const std::array args{ "application", option.c_str(), "--list-scenarios", path.c_str() };

            testing::internal::CaptureStderr();
            const auto output = RunWithArgs(args, EXIT_FAILURE);
            const auto errors = testing::internal::GetCapturedStderr();

            EXPECT_THAT(output, testing::IsEmpty());
            EXPECT_THAT(errors, testing::HasSubstr("Language not supported"));
        }
    }

    TEST_F(TestApplication, DefaultAndExplicitEnglishRemainUnchanged)
    {
        auto tmp = engine::test_helper::TemporaryFile{ "language-english.feature" };
        const auto path = tmp.Path().string();
        tmp << "Feature: English feature\n"
               "  Scenario: English scenario\n";

        const std::array defaultArgs{ "application", "--list-scenarios", path.c_str() };
        const std::array englishArgs{ "application", "--language", "en", "--list-scenarios", path.c_str() };
        const auto expected = "English feature.English scenario\t" + path + ":2\n";

        EXPECT_THAT(RunWithArgs(defaultArgs, EXIT_SUCCESS), testing::StrEq(expected));
        EXPECT_THAT(RunWithArgs(englishArgs, EXIT_SUCCESS), testing::StrEq(expected));
    }

}
