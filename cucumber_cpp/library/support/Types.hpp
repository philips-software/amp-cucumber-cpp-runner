#ifndef SUPPORT_TYPES_HPP
#define SUPPORT_TYPES_HPP

#include "cucumber/messages/GherkinDocument.hpp"
#include "cucumber/messages/Location.hpp"
#include "cucumber/messages/Pickle.hpp"
#include "cucumber/tag-expressions/Model.hpp"
#include <cstddef>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace cucumber_cpp::library::support
{
    struct RunOptions
    {
        enum class Ordering
        {
            defined,
            reverse,
        };

        struct Sources
        {
            std::set<std::filesystem::path, std::less<>> paths{};
            std::unique_ptr<cucumber::tag_expressions::Expression> tagExpression;
            std::vector<std::string> nameRegexes{};
            Ordering ordering{ Ordering::defined };
            std::string language{ "en" };

        } sources;

        struct Runtime
        {
            bool dryRun{ false };
            bool failFast{ false };
            bool failGlobalHookFast{ false };
            std::size_t retry{ 0 };
            bool strict{ true };
            std::unique_ptr<cucumber::tag_expressions::Expression> retryTagExpression{};
            bool featureHooks{ false };
            std::optional<std::size_t> repeat{};
            std::unique_ptr<cucumber::tag_expressions::Expression> repeatTagExpression{};
        } runtime;

        struct RunEnvironment
        {
            std::optional<std::filesystem::path> cwd;
            std::optional<std::vector<const char*>> env;
        } runEnvironment;
    };

    struct PickleSource
    {
        std::shared_ptr<const cucumber::messages::Pickle> pickle;
        std::shared_ptr<const cucumber::messages::GherkinDocument> gherkinDocument;
        std::shared_ptr<const cucumber::messages::Location> location;
    };

    struct Runtime
    {
        virtual ~Runtime() = default;
        virtual bool Run() = 0;
    };

    struct RuntimeAdapter
    {
        virtual ~RuntimeAdapter() = default;
        virtual bool Run() = 0;
    };

}

#endif
