#ifndef ENGINE_EXECUTION_CONTEXT_HPP
#define ENGINE_EXECUTION_CONTEXT_HPP

#include "cucumber/cucumber-expressions/SourceLocation.hpp"
#include "cucumber_cpp/library/context/Context.hpp"
#include "cucumber_cpp/library/util/Body.hpp"
#include "cucumber_cpp/library/util/StepOrHookStarted.hpp"
#include <istream>
#include <optional>
#include <string>
#include <variant>

namespace cucumber_cpp::library::util
{
    struct Broadcaster;
}

namespace cucumber_cpp::library::engine
{
    using util::StepPending;
    using util::StepSkipped;

    struct AttachOptions
    {
        std::string mediaType;
        std::optional<std::string> fileName;
    };

    using OptionsOrMediaType = std::variant<std::string, AttachOptions>;

    struct ExecutionContext
    {
        ExecutionContext(util::Broadcaster& broadCaster, context::Context& context, util::StepOrHookStarted stepOrHookStarted);

    protected:
        void Attach(std::string data, OptionsOrMediaType mediaType) const;
        void Attach(std::istream& data, OptionsOrMediaType mediaType) const;
        void Log(std::string text) const;
        void Link(std::string url, std::optional<std::string> title = std::nullopt) const;

        [[noreturn]] static void Skipped(const std::string& message = "", cucumber::cucumber_expressions::SourceLocation current = cucumber::cucumber_expressions::SourceLocation::current()) noexcept(false);
        [[noreturn]] static void Pending(const std::string& message = "", cucumber::cucumber_expressions::SourceLocation current = cucumber::cucumber_expressions::SourceLocation::current()) noexcept(false);

        context::Context& context;

    private:
        util::Broadcaster& broadCaster;
        util::StepOrHookStarted stepOrHookStarted;
    };
}

#endif
