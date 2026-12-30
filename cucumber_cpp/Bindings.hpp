#ifndef CUCUMBER_CPP_BINDINGS_HPP
#define CUCUMBER_CPP_BINDINGS_HPP

#include "cucumber_cpp/Steps.hpp"
#include "cucumber_cpp/library/BindingCallable.hpp"
#include "cucumber_cpp/library/engine/Hook.hpp"
#include "cucumber_cpp/library/support/BindingSession.hpp"
#include "cucumber_cpp/library/support/DefinitionRegistration.hpp"
#include "cucumber_cpp/library/support/HookRegistry.hpp"
#include "cucumber_cpp/library/support/StepRegistry.hpp"
#include "cucumber_cpp/library/support/StepType.hpp"
#include "cucumber_cpp/library/support/SupportCodeLibrary.hpp"
#include "cucumber_cpp/library/util/Body.hpp"
#include "cucumber_cpp/library/util/HookData.hpp"
#include "cucumber_cpp/library/util/HookFactory.hpp"
#include "cucumber_cpp/library/util/ScenarioInfo.hpp"
#include "cucumber_cpp/library/util/StepFactory.hpp"
#include "cucumber_cpp/library/util/StepOrHookStarted.hpp"
#include "cucumber_cpp/library/util/TestStepResult.hpp"
#include <cstddef>
#include <cucumber/cucumber-expressions/SourceLocation.hpp>
#include <list>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <utility>
#include <vector>

namespace cucumber_cpp
{
    class StepContext : public library::engine::StepBase
    {
    public:
        using StepBase::Attach;
        using StepBase::Link;
        using StepBase::Log;
        using StepBase::Pending;
        using StepBase::Skipped;
        using StepBase::Step;
        using StepBase::StepBase;

        [[nodiscard]] cucumber_cpp::Context& Context() const
        {
            return context;
        }

        [[nodiscard]] const std::optional<Table>& DataTable() const
        {
            return dataTable;
        }

        [[nodiscard]] const std::optional<cucumber_cpp::DocString>& DocString() const
        {
            return docString;
        }
    };

    class HookContext : public library::engine::HookBase
    {
    public:
        HookContext(library::util::Broadcaster& broadcaster, cucumber_cpp::Context& context,
            library::util::StepOrHookStarted started, std::optional<library::util::ScenarioInfo> scenario, bool hasError)
            : HookBase{ broadcaster, context, std::move(started), hasError }
            , scenario{ std::move(scenario) }
        {}

        using HookBase::Attach;
        using HookBase::Link;
        using HookBase::Log;
        using HookBase::Pending;
        using HookBase::Skipped;

        [[nodiscard]] cucumber_cpp::Context& Context() const
        {
            return context;
        }

        [[nodiscard]] bool HasError() const
        {
            return hasError;
        }

        [[nodiscard]] const std::optional<library::util::ScenarioInfo>& ScenarioInfo() const
        {
            return scenario;
        }

    private:
        std::optional<library::util::ScenarioInfo> scenario;
    };

    template<class Signature, class F>
    auto WithSignature(F&& callable)
    {
        return library::detail::SignatureCallable<Signature, std::decay_t<F>>{ std::forward<F>(callable) };
    }
}

namespace cucumber_cpp::library::detail
{
    template<class T, class F, class Context>
    struct BindingBody : util::Body
        , Context
    {
        template<class... Args>
        BindingBody(util::TestStepResult& result, T& binding, std::shared_ptr<F> callable, Args&&... args)
            : util::Body{ result }
            , Context{ std::forward<Args>(args)... }
            , binding{ binding }
            , callable{ std::move(callable) }
        {}

    private:
        void Execute(const util::ExecuteArgs& args) override
        {
            InvokeArguments(*callable, binding, static_cast<Context&>(*this), args);
        }

        T& binding;
        std::shared_ptr<F> callable;
    };
}

namespace cucumber_cpp
{
    template<class T>
    class Binding : public library::support::BindingInstance
    {
        using Location = cucumber::cucumber_expressions::SourceLocation;
        using StepType = library::support::StepType;
        using HookType = library::util::HookType;

    public:
        Binding() = default;
        Binding(const Binding&) = delete;
        Binding& operator=(const Binding&) = delete;
        Binding(Binding&&) = delete;
        Binding& operator=(Binding&&) = delete;

        template<class F>
        void Given(std::string pattern, F callable, Location location = Location::current())
        {
            RegisterStep(std::move(pattern), StepType::given, std::move(callable), location);
        }

        template<class F>
        void When(std::string pattern, F callable, Location location = Location::current())
        {
            RegisterStep(std::move(pattern), StepType::when, std::move(callable), location);
        }

        template<class F>
        void Then(std::string pattern, F callable, Location location = Location::current())
        {
            RegisterStep(std::move(pattern), StepType::then, std::move(callable), location);
        }

        template<class F>
        void Step(std::string pattern, F callable, Location location = Location::current())
        {
            RegisterStep(std::move(pattern), StepType::any, std::move(callable), location);
        }

        template<class F>
        void BeforeAll(F callable, library::support::GlobalHook options = library::support::GlobalHook(), Location location = Location::current())
        {
            RegisterHook(HookType::beforeAll, std::move(callable), options, location);
        }

        template<class F>
        void AfterAll(F callable, library::support::GlobalHook options = library::support::GlobalHook(), Location location = Location::current())
        {
            RegisterHook(HookType::afterAll, std::move(callable), options, location);
        }

        template<class F>
        void BeforeFeature(F callable, library::support::Hook options = library::support::Hook(), Location location = Location::current())
        {
            RegisterHook(HookType::beforeFeature, std::move(callable), options, location);
        }

        template<class F>
        void AfterFeature(F callable, library::support::Hook options = library::support::Hook(), Location location = Location::current())
        {
            RegisterHook(HookType::afterFeature, std::move(callable), options, location);
        }

        template<class F>
        void BeforeScenario(F callable, library::support::Hook options = library::support::Hook(), Location location = Location::current())
        {
            RegisterHook(HookType::before, std::move(callable), options, location);
        }

        template<class F>
        void AfterScenario(F callable, library::support::Hook options = library::support::Hook(), Location location = Location::current())
        {
            RegisterHook(HookType::after, std::move(callable), options, location);
        }

        template<class F>
        void BeforeStep(F callable, library::support::Hook options = library::support::Hook(), Location location = Location::current())
        {
            RegisterHook(HookType::beforeStep, std::move(callable), options, location);
        }

        template<class F>
        void AfterStep(F callable, library::support::Hook options = library::support::Hook(), Location location = Location::current())
        {
            RegisterHook(HookType::afterStep, std::move(callable), options, location);
        }

    private:
        void LoadInto(library::support::BindingSession& target) final // NOLINT(misc-override-with-different-visibility): Keep internal to the runner, not binding authors.
        {
            struct LoadingScope
            {
                Binding& binding;

                ~LoadingScope()
                {
                    binding.loading = false;
                    binding.definitions.clear();
                }
            };

            loading = true;
            const LoadingScope loadingScope{ *this };
            static_cast<T*>(this)->Load();
            for (auto& definition : definitions)
            {
                target.Add(std::move(definition));
            }
        }

        void Add(library::support::Entry entry)
        {
            if (!loading)
            {
                throw std::logic_error{ "Binding definitions may only be registered inside Load()" };
            }
            definitions.push_back(std::move(entry));
        }

        template<class F>
        void RegisterStep(std::string pattern, StepType type, F callable, Location location)
        {
            auto types = library::detail::ArgumentTypes<StepContext, F>();
            auto state = std::make_shared<F>(std::move(callable));
            auto* binding = static_cast<T*>(this);
            library::util::StepFactory factory = [binding, state](library::util::TestStepResult& result,
                                                     const library::runtime::NestedTestCaseRunner& nested, library::util::Broadcaster& broadcaster,
                                                     cucumber_cpp::Context& context, library::util::StepOrHookStarted started,
                                                     const std::optional<Table>& table, const std::optional<cucumber_cpp::DocString>& docString)
            {
                return std::make_unique<library::detail::BindingBody<T, F, StepContext>>(result, *binding, state, nested, broadcaster, context, std::move(started), table, docString);
            };
            Add(library::support::StepStringRegistration::Entry{ type, std::move(pattern), std::move(factory), location, std::move(types) });
        }

        template<class F, class Options>
        void RegisterHook(HookType type, F callable, Options options, Location location)
        {
            library::detail::ArgumentTypes<HookContext, F>();
            using Arguments = typename library::detail::CallableTraits<F>::Arguments;
            static_assert(std::tuple_size_v<Arguments> == library::detail::ContextOffset<HookContext, Arguments>::value,
                "Binding hooks accept no arguments or one HookContext reference");
            auto state = std::make_shared<F>(std::move(callable));
            auto* binding = static_cast<T*>(this);
            library::util::HookFactory factory = [binding, state](library::util::TestStepResult& result,
                                                     library::util::Broadcaster& broadcaster, cucumber_cpp::Context& context,
                                                     library::util::StepOrHookStarted started, std::optional<library::util::ScenarioInfo> scenario, bool hasError)
            {
                return std::make_unique<library::detail::BindingBody<T, F, HookContext>>(result, *binding, state, broadcaster, context, std::move(started), std::move(scenario), hasError);
            };
            library::support::HookEntry entry{ type, options, std::move(factory), location };
            // Options hold views; keep the text alive until the session takes its own copy.
            for (auto* text : { &entry.expression, &entry.name })
            {
                if (*text)
                {
                    *text = hookStrings.emplace_back(**text);
                }
            }
            Add(std::move(entry));
        }

        bool loading{ false };
        std::vector<library::support::Entry> definitions;
        std::list<std::string> hookStrings;
    };

    template<class T>
    std::size_t RegisterBinding(cucumber::cucumber_expressions::SourceLocation location = cucumber::cucumber_expressions::SourceLocation::current()) noexcept(true)
    {
        static_assert(std::is_base_of_v<Binding<T>, T>, "Registered bindings must derive from Binding<T>");
        auto factory = []() -> std::unique_ptr<library::support::BindingInstance>
        {
            return std::make_unique<T>();
        };
        return library::support::DefinitionRegistration::Instance().RegisterBinding({ std::move(factory), typeid(T).name(), location });
    }
}

#define CCR_BINDING_CONCAT_IMPL(lhs, rhs) lhs##rhs
#define CCR_BINDING_CONCAT(lhs, rhs) CCR_BINDING_CONCAT_IMPL(lhs, rhs)

#define CCR_BINDING_BODY(name, base)                                                                                                      \
    namespace                                                                                                                             \
    {                                                                                                                                     \
        static_assert(!std::is_base_of_v<cucumber_cpp::library::support::BindingInstance, base>, /* NOLINT(bugprone-macro-parentheses) */ \
            "BINDING_F fixture must not derive from cucumber_cpp::Binding or BindingInstance: this would create a diamond");              \
        struct name : base /* NOLINT(misc-multiple-inheritance, bugprone-macro-parentheses) */                                            \
            , cucumber_cpp::Binding<name>                                                                                                 \
        {                                                                                                                                 \
            void Load();                                                                                                                  \
        };                                                                                                                                \
        const auto CCR_BINDING_CONCAT(bindingRegistration, __LINE__) = cucumber_cpp::RegisterBinding<name>();                             \
    }                                                                                                                                     \
    void name::Load()

namespace cucumber_cpp::library::detail
{
    struct EmptyBindingFixture
    {};
}

/// Defines a binding: steps and hooks that share one fixture instance for the whole run.
///
/// The body that follows the macro is the `Load()` function of a class derived from
/// the fixture, so `this` and the members of the fixture are available in it. `Load()`
/// registers steps with `Given`, `When`, `Then` and `Step`, and hooks with `BeforeAll`,
/// `AfterAll`, `BeforeFeature`, `AfterFeature`, `BeforeScenario`, `AfterScenario`,
/// `BeforeStep` and `AfterStep`; these functions throw `std::logic_error` when called
/// outside `Load()`. A step or hook is a lambda, a free function or a member function
/// of the fixture.
///
/// The parameters of a step match the parameters of its expression, in order, as values
/// or `const` references, optionally preceded by a `cucumber_cpp::StepContext&`. A hook
/// takes no parameters or a `cucumber_cpp::HookContext&`. Parameters that do not match
/// the expression fail the run before the first scenario, also with `--dry-run`.
///
/// The runner constructs the binding and calls `Load()` once per run, before the
/// `BeforeAll` hooks, and destroys it after the `AfterAll` hooks. The fixture state is
/// shared by all features, scenarios, retries and repeats of the run.
///
/// @code
/// struct Counter
/// {
///     void Add(std::int32_t amount)
///     {
///         value += amount;
///     }
///
///     std::int32_t value{ 0 };
/// };
///
/// BINDING_F(Counter)
/// {
///     BeforeScenario([this]()
///         {
///             value = 0;
///         });
///
///     Given("the counter increases by {int}", &Counter::Add);
///
///     Then("the counter is {int}", [this](std::int32_t expected)
///         {
///             ASSERT_THAT(value, testing::Eq(expected));
///         });
/// }
/// @endcode
///
/// @param fixture The class that holds the state of the binding. It must be default
/// constructible and must not derive from cucumber_cpp::Binding.
#define BINDING_F(fixture) CCR_BINDING_BODY(CCR_BINDING_CONCAT(BindingImpl, __LINE__), fixture)

/// Defines a binding without a fixture, in a class with the given name.
///
/// Works like BINDING_F, for steps and hooks that need no state of their own. The
/// class is declared in an anonymous namespace, so the name only has to be unique
/// within its source file.
///
/// @code
/// BINDING(Greetings)
/// {
///     Given("a greeting for {word}", [](cucumber_cpp::StepContext& step, const std::string& name)
///         {
///             step.Context().InsertAt("greeting", "hello " + name);
///         });
/// }
/// @endcode
///
/// @param name The name of the generated class.
#define BINDING(name) CCR_BINDING_BODY(name, cucumber_cpp::library::detail::EmptyBindingFixture)

#endif
