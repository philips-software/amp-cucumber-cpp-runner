#ifndef CUCUMBER_CPP_APPLICATION_HPP
#define CUCUMBER_CPP_APPLICATION_HPP

// IWYU pragma: private, include "cucumber_cpp/CucumberCpp.hpp"
// IWYU pragma: friend cucumber_cpp/.*

#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber_cpp/library/api/Formatters.hpp"
#include "cucumber_cpp/library/context/Context.hpp"
#include "cucumber_cpp/library/plugin/DynamicLibraryManager.hpp"
#include "cucumber_cpp/library/support/DefinitionRegistration.hpp"
#include "cucumber_cpp/library/support/Types.hpp"
#include "cucumber_cpp/library/util/Broadcaster.hpp"
#include "cucumber_cpp/library/util/Duration.hpp"
#include "cucumber_cpp/library/util/Timestamp.hpp"
#include <CLI/App.hpp>
#include <CLI/CLI.hpp>
#include <CLI/Validators.hpp>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace cucumber_cpp::library
{
    struct PluginSession;

    /// Command line application that discovers the registered steps, hooks and
    /// parameter types, and runs the Cucumber features.
    ///
    /// Create an instance in `main()`, optionally extend its command line with
    /// CliParser() and share values with the steps through ProgramContext(), and
    /// return the result of Run().
    ///
    /// @code
    /// int main(int argc, char** argv)
    /// {
    ///     cucumber_cpp::Application application{};
    ///     return application.Run(argc, argv);
    /// }
    /// @endcode
    struct Application
    {
        struct Options
        {
            bool dumpConfig{ false };

            std::set<std::string, std::less<>> paths{ { (std::filesystem::path(".") / "features").string() } };

            bool dryRun{ false };
            bool failFast{ false };
            bool failGlobalHookFast{ false };

            std::set<std::string, std::less<>> format{ "summary" };
            std::string formatOptions{ R"({})" };

            std::string language{ "en" };

            enum support::RunOptions::Ordering ordering{ support::RunOptions::Ordering::defined };

            std::size_t retry{ 0 };
            std::vector<std::string> retryTagFilter;
            std::optional<std::size_t> repeat;
            std::vector<std::string> repeatTagFilter;

            bool strict{ true };

            bool featureHooks{ false };

            bool recursive{ true };

            std::vector<std::string> tags;

            std::vector<std::string> nameRegexes;
            bool listScenarios{ false };

            std::vector<std::string> loadPaths;
        };

        explicit Application(std::shared_ptr<context::ContextStorageFactory> contextStorageFactory = std::make_shared<context::ContextStorageFactoryImpl>(), bool removeDefaultGoogleTestListener = true,
            std::unique_ptr<util::Stopwatch> stopwatch = std::make_unique<util::StopWatchHighResolutionClock>(),
            std::unique_ptr<util::TimestampGenerator> timestampGenerator = std::make_unique<util::TimestampGeneratorSystemClock>());

        ~Application();

        /// Parses the command line, loads plugins and runs the features.
        ///
        /// @param argc Number of command line arguments.
        /// @param argv The command line arguments.
        /// @return `0` when the run passed, a non-zero exit code otherwise.
        [[nodiscard]] int Run(int argc, const char* const* argv);

        /// The command line parser. Add your own options to it before calling Run().
        CLI::App& CliParser();

        /// The context that lives for the whole run. It is the parent of the feature
        /// and scenario contexts, so values stored here are visible in every step and hook.
        context::Context& ProgramContext();

        /// The registry with the parameter types that Cucumber expressions can use.
        cucumber::cucumber_expressions::ParameterRegistry& ParameterRegistration();

        /// The formatters that can be selected with `--format`.
        api::Formatters& Formatters();

    private:
        void DryRunFeatures();
        [[nodiscard]] int RunFeatures();
        [[nodiscard]] int ListScenarios();

        Options options;

        CLI::App cli;

        std::shared_ptr<context::ContextStorageFactory> contextStorageFactory;
        std::unique_ptr<context::Context> programContext{ std::make_unique<context::Context>(contextStorageFactory) };
        context::Context& programContextRef{ *programContext };

        api::Formatters formatters;

        util::Broadcaster broadcaster;

        plugin::DynamicLibraryManager dynamicLibraryManager;

        cucumber::cucumber_expressions::ParameterRegistry parameterRegistry{ cucumber_cpp::library::support::DefinitionRegistration::Instance().GetRegisteredParameters() };
        bool removeDefaultGoogleTestListener;
        std::unique_ptr<util::Stopwatch> stopwatch;
        std::unique_ptr<util::TimestampGenerator> timestampGenerator;

        // Declared last so it is destroyed first: unloading plugins runs their static
        // destructors, which may still reference the host-owned stopwatch/timestampGenerator.
        std::unique_ptr<PluginSession> pluginSession;

        bool runPassed{ false };
    };
}

#endif
