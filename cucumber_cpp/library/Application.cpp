#include "cucumber_cpp/library/Application.hpp"
#include "CLI/App.hpp"
#include "CLI/CLI.hpp"
#include "CLI/Error.hpp"
#include "CLI/Option.hpp"
#include "CLI/Validators.hpp"
#include "cucumber/cucumber-expressions/Errors.hpp"
#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber/gherkin/Demangle.hpp"
#include "cucumber/tag-expressions/Parser.hpp"
#include "cucumber_cpp/library/Errors.hpp"
#include "cucumber_cpp/library/api/Formatters.hpp"
#include "cucumber_cpp/library/api/ListScenarios.hpp"
#include "cucumber_cpp/library/api/RunCucumber.hpp"
#include "cucumber_cpp/library/context/Context.hpp"
#include "cucumber_cpp/library/plugin/DynamicLibraryManager.hpp"
#include "cucumber_cpp/library/support/DefinitionRegistration.hpp"
#include "cucumber_cpp/library/support/Types.hpp"
#include "cucumber_cpp/library/util/Duration.hpp"
#include "cucumber_cpp/library/util/Timestamp.hpp"
#include "fmt/core.h"
#include "fmt/format.h"
#include "fmt/ranges.h"
#include <algorithm>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace cucumber_cpp::library
{
    struct PluginSession
    {
        explicit PluginSession(plugin::DynamicLibraryManager& manager, const std::vector<std::string>& paths)
            : manager{ manager }
        {
            support::DefinitionRegistration::Instance().TakeSnapshot();
            cucumber::cucumber_expressions::ConverterRegistry::TakeSnapshot();

            try
            {
                manager.Load(paths);
            }
            catch (...)
            {
                Cleanup();
                throw;
            }
        }

        ~PluginSession()
        {
            try
            {
                Cleanup();
            }
            catch (...)
            {
                // A destructor must not propagate exceptions.
            }
        }

        PluginSession(const PluginSession&) = delete;
        PluginSession& operator=(const PluginSession&) = delete;

    private:
        void Cleanup()
        {
            support::DefinitionRegistration::Instance().UnregisterPlugins();
            cucumber::cucumber_expressions::ConverterRegistry::RestoreSnapshot();
            manager.UnloadAll();
        }

        plugin::DynamicLibraryManager& manager;
    };

    namespace
    {
        bool IsFeatureFile(const std::filesystem::directory_entry& entry)
        {
            return std::filesystem::is_regular_file(entry) && entry.path().has_extension() && entry.path().extension() == ".feature";
        }

        void CollectFilesFromDirectory(std::set<std::filesystem::path, std::less<>>& foundFiles, const std::filesystem::path& folder, const Application::Options& options)
        {
            if (options.recursive)
            {
                for (const auto& entry : std::filesystem::recursive_directory_iterator{ folder })
                {
                    if (IsFeatureFile(entry))
                    {
                        foundFiles.emplace(entry.path());
                    }
                }
            }
            else
            {
                for (const auto& entry : std::filesystem::directory_iterator{ folder })
                {
                    if (IsFeatureFile(entry))
                    {
                        foundFiles.emplace(entry.path());
                    }
                }
            }
        }

        std::set<std::filesystem::path, std::less<>> GetFeatureFiles(const Application::Options& options)
        {
            std::set<std::filesystem::path, std::less<>> foundFiles;

            for (const auto& feature : options.paths)
                if (std::filesystem::is_directory(feature))
                    CollectFilesFromDirectory(foundFiles, feature, options);
                else if (IsFeatureFile(std::filesystem::directory_entry{ feature }))
                    foundFiles.emplace(feature);

            return foundFiles;
        }

        support::RunOptions::Sources MakeSources(const Application::Options& options)
        {
            support::RunOptions::Sources sources{};
            sources.paths = GetFeatureFiles(options);
            sources.tagExpression = cucumber::tag_expressions::Parse(fmt::to_string(fmt::join(options.tags, " ")));
            sources.nameRegexes = options.nameRegexes;
            sources.ordering = options.ordering;
            sources.language = options.language;
            return sources;
        }
    }

    Application::Application(std::shared_ptr<context::ContextStorageFactory> contextStorageFactory, bool removeDefaultGoogleTestListener,
        std::unique_ptr<util::Stopwatch> stopwatch,
        std::unique_ptr<util::TimestampGenerator> timestampGenerator)
        : contextStorageFactory{ std::move(contextStorageFactory) }
        , removeDefaultGoogleTestListener{ removeDefaultGoogleTestListener }
        , stopwatch{ std::move(stopwatch) }
        , timestampGenerator{ std::move(timestampGenerator) }
    {
        cli.set_config("--config", "cucumber.toml");
        // CLI11 defaults to '/option' parsing on Windows, which rejects POSIX-style absolute paths.
        cli.allow_windows_style_options(false);
    }

    Application::~Application() = default;

    int Application::Run(int argc, const char* const* argv)
    {
        const auto formattersSet = formatters.GetAvailableFormatterNames();

        std::vector<std::string> formatterNames;
        std::transform(formattersSet.begin(), formattersSet.end(), std::back_inserter(formatterNames), [](const auto& pair)
            {
                if (pair.second)
                {
                    return fmt::format("{}<<:output>>", pair.first);
                }
                else
                {
                    return pair.first;
                }
            });

        const auto formatterDescription = fmt::format("{{{}}}", fmt::join(formatterNames, ","));

        CLI::Validator formatValidator{ [&formattersSet](const std::string& str) -> std::string
            {
                const api::FormatterOption option{ str };
                const auto iter = std::find_if(formattersSet.begin(), formattersSet.end(), [&option](const std::pair<std::string, bool>& formatter)
                    {
                        return formatter.first == option.name;
                    });

                if (iter == formattersSet.end())
                    return fmt::format("'{}' is not a valid formatter", option.name);
                else
                    return "";
            },
            formatterDescription };

        try
        {
            const std::map<std::string, support::RunOptions::Ordering, std::less<>> orderingMap{
                { "defined", support::RunOptions::Ordering::defined },
                { "reverse", support::RunOptions::Ordering::reverse },
            };

            cli.add_flag("--dump-config", options.dumpConfig, "Dump the configuration");

            cli.add_flag("-d,--dry-run", options.dryRun, "Perform a dry run without executing steps")->default_val(options.dryRun);
            cli.add_flag("--fail-fast", options.failFast, "Stop execution on first failure")->default_val(options.failFast);
            cli.add_flag("--fail-global-hook-fast", options.failGlobalHookFast, "Stop execution on first global hook failure")->default_val(options.failGlobalHookFast);
            cli.add_option("--format", options.format, "specify the output format, optionally supply PATH to redirect formatter output.")->check(formatValidator)->default_val(options.format);
            cli.add_option("--format-options", options.formatOptions, "provide options for formatters")->default_val(options.formatOptions);
            cli.add_option("--language", options.language, "Default language for feature files, eg 'en'")->default_str(options.language);
            cli.add_option("--order", options.ordering, "Run scenarios in specificed order")->transform(CLI::CheckedTransformer(orderingMap, CLI::ignore_case))->default_val(options.ordering);
            auto* retryOpt = cli.add_option("--retry", options.retry, "Number of times to retry failed scenarios")->default_val(options.retry);
            auto* retryTagOpt = cli.add_option("--retry-tag-filter", options.retryTagFilter, "Only retry scenarios matching this tag expression")->needs(retryOpt);
            auto* repeatOpt = cli.add_option("--repeat", options.repeat, "Total number of unconditional scenario executions, including the initial execution")
                                  ->check(CLI::PositiveNumber)
                                  ->excludes(retryOpt);
            auto* repeatTagOpt = cli.add_option("--repeat-tag-filter", options.repeatTagFilter, "Only repeat scenarios matching this tag expression")->needs(repeatOpt);
            cli.add_flag("--strict,!--no-strict", options.strict, "Fail if there are pending steps")->default_val(options.strict);
            cli.add_flag("--feature-hooks,!--no-feature-hooks", options.featureHooks, "Run Before/After Feature hooks, note these are non-standard and are not supported by messages")->default_val(options.featureHooks);
            cli.add_flag("--recursive,!--no-recursive", options.recursive, "Search for feature files recursively")->default_val(options.recursive);

            CLI::deprecate_option(cli.add_option("--tag", options.tags, "Cucumber tag expression"), "-t,--tags");
            cli.add_option("-t,--tags", options.tags, "Cucumber tag expression");

            CLI::deprecate_option(cli.add_option("-f,--feature", options.paths, "Paths to where your feature files are"), "paths");
            cli.add_option("paths", options.paths, "Paths to where your feature files are, defaults to \"./features\"")->default_val(options.paths);

            cli.add_option("--load", options.loadPaths, "Load cucumber step/hook/parameter dynamic libraries from files or directories");

            auto* listScenariosOpt = cli.add_flag("--list-scenarios", options.listScenarios, "List scenario test names and exit");
            auto* nameOpt = cli.add_option("-n,--name", options.nameRegexes, "Only run scenarios with name matching the regex pattern")->excludes(listScenariosOpt);

            ProgramContext().InsertRef(options);

            cli.parse(argc, argv);

            if (options.dumpConfig)
            {
                retryOpt->configurable(!options.repeat.has_value());
                retryTagOpt->configurable(!options.repeat.has_value());
                repeatOpt->configurable(options.repeat.has_value());
                repeatTagOpt->configurable(options.repeat.has_value());

                listScenariosOpt->configurable(!listScenariosOpt->empty());
                nameOpt->configurable(listScenariosOpt->empty());

                std::ofstream{ "cucumber.toml" }
                    << cli.config_to_str(true, true);
            }

            if (!options.loadPaths.empty())
                pluginSession = std::make_unique<PluginSession>(dynamicLibraryManager, options.loadPaths);

            if (options.listScenarios)
                return ListScenarios();

            return RunFeatures();
        }
        catch (const CLI::ParseError& e)
        {
            return cli.exit(e);
        }
        catch (const InternalError& error)
        {
            std::cout << fmt::format("InternalError error:\n{}\n", error.what());
            return EXIT_FAILURE;
        }
        catch (const cucumber::cucumber_expressions::Error& error)
        {
            std::cout << fmt::format("Cucumber Expression error:\n{}\n", error.what());
            return EXIT_FAILURE;
        }
        catch (const std::exception& error)
        {
            std::cout << fmt::format("{}:\n{}\n", cucumber::gherkin::detail::Demangle(typeid(error).name()).get(), error.what());
            return EXIT_FAILURE;
        }
        catch (...)
        {
            std::cout << "Unknown error";
            return EXIT_FAILURE;
        }
    }

    CLI::App& Application::CliParser()
    {
        return cli;
    }

    context::Context& Application::ProgramContext()
    {
        return programContextRef;
    }

    cucumber::cucumber_expressions::ParameterRegistry& Application::ParameterRegistration()
    {
        return parameterRegistry;
    }

    api::Formatters& Application::Formatters()
    {
        return formatters;
    }

    int Application::RunFeatures()
    {
        support::RunOptions runOptions{};
        runOptions.sources = MakeSources(options);
        runOptions.runtime.dryRun = options.dryRun;
        runOptions.runtime.failFast = options.failFast;
        runOptions.runtime.failGlobalHookFast = options.failGlobalHookFast;
        runOptions.runtime.retry = options.retry;
        runOptions.runtime.strict = options.strict;
        runOptions.runtime.retryTagExpression = cucumber::tag_expressions::Parse(fmt::to_string(fmt::join(options.retryTagFilter, " ")));
        runOptions.runtime.featureHooks = options.featureHooks;
        runOptions.runtime.repeat = options.repeat;
        runOptions.runtime.repeatTagExpression = cucumber::tag_expressions::Parse(fmt::to_string(fmt::join(options.repeatTagFilter, " ")));

        const auto runPassed = api::RunCucumber(runOptions, parameterRegistry, *programContext, broadcaster, formatters, options.format, options.formatOptions);
        return runPassed ? EXIT_SUCCESS : EXIT_FAILURE;
    }

    int Application::ListScenarios()
    {
        const auto scenarios = api::ListScenarios(MakeSources(options), broadcaster);
        if (!scenarios)
            return EXIT_FAILURE;

        for (const auto& scenario : *scenarios)
            fmt::println("{}", scenario);

        return EXIT_SUCCESS;
    }
}
