#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber/cucumber-expressions/SourceLocation.hpp"
#include "cucumber_cpp/Bindings.hpp"
#include "cucumber_cpp/library/Application.hpp"
#include "cucumber_cpp/library/BindingCallable.hpp"
#include "cucumber_cpp/library/engine/test_helper/TemporaryFile.hpp"
#include "cucumber_cpp/library/support/BindingSession.hpp"
#include "cucumber_cpp/library/support/StepRegistry.hpp"
#include "cucumber_cpp/library/support/StepType.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <array>
#include <cstdint>
#include <exception>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <typeindex>
#include <utility>
#include <variant>
#include <vector>

namespace
{
    testing::MockFunction<void(const std::string&)>* observer{ nullptr };
    bool invalidDefinition{ false };
    bool loadFailure{ false };
    bool constructorFailure{ false };

    void Record(const std::string& event)
    {
        if (observer != nullptr)
        {
            observer->Call(event);
        }
    }

    void FreeBindingStep()
    {
        Record("free-function");
    }

    BINDING(NamedBinding)
    {
        Given("named binding free function", &FreeBindingStep);
        Then("named binding zero-argument lambda", []()
            {
                Record("zero-argument");
            });
    }

    struct BindingFixture
    {
        BindingFixture()
        {
            Record("constructed");
            if (constructorFailure)
            {
                throw std::runtime_error{ "intentional binding constructor failure" };
            }
        }

        ~BindingFixture()
        {
            Record("destroyed:" + std::to_string(value));
        }

        void Receive(std::int32_t input)
        {
            value += input;
            Record("member:" + std::to_string(value));
        }

        void Check(std::int32_t expected) const noexcept
        {
            EXPECT_EQ(value, expected);
            Record("checked:" + std::to_string(value));
        }

        void Overloaded(std::int32_t input)
        {
            Receive(input);
        }

        void Overloaded(const std::string&)
        {}

        std::int32_t value{ 0 };
    };

    BINDING_F(BindingFixture)
    {
        Record("loaded");
        if (loadFailure)
        {
            throw std::runtime_error{ "intentional Load failure" };
        }
        if (invalidDefinition)
        {
            Given("invalid unused binding {int}", [](std::string) {});
        }

        Given("binding receives {int}", &BindingFixture::Receive);
        Given("binding overload receives {int}", static_cast<void (BindingFixture::*)(std::int32_t)>(&BindingFixture::Overloaded));
        When("binding adds {int}", [this](std::int32_t input)
            {
                value += input;
                Record("lambda:" + std::to_string(value));
            });
        Then("binding contains {int}", &BindingFixture::Check);
        When("binding calls a nested step", [](cucumber_cpp::StepContext& execution)
            {
                execution.Step("binding receives 3");
            });
        When("binding greets {word} with {string}", [](cucumber_cpp::StepContext& execution, std::string name, const std::string& greeting)
            {
                execution.Context().InsertAt("binding-greeting", greeting + " " + name);
                Record("greeting:" + execution.Context().Get<std::string>("binding-greeting"));
            });
        When(R"(^binding optional(?: (word))?$)", cucumber_cpp::WithSignature<void(std::optional<std::string>)>([](auto input)
                                                      {
                                                          EXPECT_FALSE(input.has_value());
                                                          Record("optional");
                                                      }));
        When("binding fails", []()
            {
                throw std::runtime_error{ "binding body failure" };
            });
        When("binding retries", [this]()
            {
                ++value;
                Record("retry:" + std::to_string(value));
                if (value == 1)
                {
                    throw std::runtime_error{ "retry this binding" };
                }
            });
        Then("binding owns a move-only capture", [input = std::make_unique<std::int32_t>(7)]()
            {
                EXPECT_EQ(*input, 7);
                Record("move-only");
            });
        Then("binding sees a doc string", [](cucumber_cpp::StepContext& execution)
            {
                ASSERT_TRUE(execution.DocString().has_value());
                EXPECT_EQ(execution.DocString()->content, "binding text");
                execution.Context().InsertAt("binding-context", std::int32_t{ 42 });
                Record("doc-string");
            });
        BeforeAll([]()
            {
                Record("before-all");
            });
        AfterAll([this]()
            {
                Record("after-all:" + std::to_string(value));
            });
        const std::string scenarioTag{ "@binding" };
        BeforeScenario([](cucumber_cpp::HookContext& execution)
            {
                ASSERT_TRUE(execution.ScenarioInfo().has_value());
                Record("before-scenario");
            },
            { scenarioTag });
        AfterScenario([]()
            {
                Record("after-scenario");
            },
            { scenarioTag });
        BeforeFeature([]()
            {
                Record("before-feature");
            },
            { "@binding-step" });
        AfterFeature([]()
            {
                Record("after-feature");
            },
            { "@binding-step" });
        BeforeStep([]()
            {
                Record("before-step");
            },
            { "@binding-step" });
        AfterStep([]()
            {
                Record("after-step");
            },
            { "@binding-step" });
    }

    struct LegacyStepFixture : cucumber_cpp::StepBase
    {
        template<class... Args>
        explicit LegacyStepFixture(Args&&... args)
            : StepBase{ std::forward<Args>(args)... }
        {
            Record("legacy-step-constructed");
        }

        ~LegacyStepFixture() override
        {
            Record("legacy-step-destroyed");
        }

        void SetUp() override
        {
            Record("legacy-step-setup");
        }

        void TearDown() override
        {
            Record("legacy-step-teardown");
        }

        std::int32_t value{ 0 };
    };

    GIVEN_F(LegacyStepFixture, "legacy binding receives {int}", (std::int32_t input))
    {
        EXPECT_EQ(value, 0);
        value += input;
        Record("legacy-step:" + std::to_string(value));
        Step("binding receives " + std::to_string(input));
    }

    struct LegacyHookFixture : cucumber_cpp::library::engine::HookImpl
    {
        template<class... Args>
        explicit LegacyHookFixture(Args&&... args)
            : HookImpl{ std::forward<Args>(args)... }
        {
            Record("legacy-hook-constructed");
        }

        ~LegacyHookFixture() override
        {
            Record("legacy-hook-destroyed");
        }

        void SetUp() override
        {
            Record("legacy-hook-setup");
        }

        void TearDown() override
        {
            Record("legacy-hook-teardown");
        }
    };

    HOOK_((cucumber_cpp::library::support::Hook{ "@legacy-binding" }), cucumber_cpp::library::util::HookType::before, LegacyHookFixture)
    {
        EXPECT_FALSE(ScenarioInfo().name.empty());
        Record("legacy-hook");
    }

    HOOK_AFTER_SCENARIO("@legacy-binding")
    {
        Record("legacy-after-scenario");
    }

    class TestBindings : public testing::Test
    {
    protected:
        void SetUp() override
        {
            observer = &calls;
        }

        void TearDown() override
        {
            observer = nullptr;
            invalidDefinition = false;
            loadFailure = false;
            constructorFailure = false;
        }

        std::string Run(const std::string& feature, const char* option = "--strict", int expected = EXIT_SUCCESS)
        {
            cucumber_cpp::library::engine::test_helper::TemporaryFile file{ "bindings.feature" };
            file << feature;
            const auto path = file.Path().string();
            const std::array args{ "application", option, "--format", "summary", "--", path.c_str() };
            testing::internal::CaptureStdout();
            cucumber_cpp::library::Application application{ std::make_shared<cucumber_cpp::library::context::ContextStorageFactoryImpl>(), false };
            const auto exitCode = application.Run(args.size(), args.data());
            const auto output = testing::internal::GetCapturedStdout();
            EXPECT_EQ(exitCode, expected) << output;
            return output;
        }

        testing::StrictMock<testing::MockFunction<void(const std::string&)>> calls;
    };

    const std::string twoScenarios =
        "@binding\nFeature: binding lifecycle\n"
        "  Scenario: first\n"
        "    Given binding receives 3\n"
        "    When binding adds 3\n"
        "    Then binding contains 6\n"
        "  Scenario: second\n"
        "    Given binding receives 3\n"
        "    When binding adds 3\n"
        "    Then binding contains 12\n";

    TEST_F(TestBindings, SharesOneInstanceAcrossHooksAndScenariosAndResetsNextRun)
    {
        const testing::InSequence sequence;
        for (int run = 0; run < 2; ++run)
        {
            EXPECT_CALL(calls, Call("constructed"));
            EXPECT_CALL(calls, Call("loaded"));
            EXPECT_CALL(calls, Call("before-all"));
            EXPECT_CALL(calls, Call("before-scenario"));
            EXPECT_CALL(calls, Call("member:3"));
            EXPECT_CALL(calls, Call("lambda:6"));
            EXPECT_CALL(calls, Call("checked:6"));
            EXPECT_CALL(calls, Call("after-scenario"));
            EXPECT_CALL(calls, Call("before-scenario"));
            EXPECT_CALL(calls, Call("member:9"));
            EXPECT_CALL(calls, Call("lambda:12"));
            EXPECT_CALL(calls, Call("checked:12"));
            EXPECT_CALL(calls, Call("after-scenario"));
            EXPECT_CALL(calls, Call("after-all:12"));
            EXPECT_CALL(calls, Call("destroyed:12"));
        }
        Run(twoScenarios);
        Run(twoScenarios);
    }

    TEST_F(TestBindings, DryRunLoadsWithoutInvokingStepsOrHooks)
    {
        const testing::InSequence sequence;
        EXPECT_CALL(calls, Call("constructed"));
        EXPECT_CALL(calls, Call("loaded"));
        EXPECT_CALL(calls, Call("destroyed:0"));
        Run(twoScenarios, "--dry-run");
    }

    TEST_F(TestBindings, ListingDoesNotConstructOrLoadBindings)
    {
        Run(twoScenarios, "--list-scenarios");
    }

    const std::string legacyScenario =
        "@legacy-binding\nFeature: legacy binding wrappers\n"
        "  Scenario: invocation-local fixtures\n"
        "    Given legacy binding receives 3\n"
        "    And legacy binding receives 3\n"
        "    Then binding contains 6\n";

    TEST_F(TestBindings, LegacyWrappersPreserveInvocationLocalFixturesAcrossRuns)
    {
        const testing::InSequence sequence;
        for (int run = 0; run < 2; ++run)
        {
            EXPECT_CALL(calls, Call("constructed"));
            EXPECT_CALL(calls, Call("loaded"));
            EXPECT_CALL(calls, Call("before-all"));
            EXPECT_CALL(calls, Call("legacy-hook-constructed"));
            EXPECT_CALL(calls, Call("legacy-hook-setup"));
            EXPECT_CALL(calls, Call("legacy-hook"));
            EXPECT_CALL(calls, Call("legacy-hook-teardown"));
            EXPECT_CALL(calls, Call("legacy-hook-destroyed"));
            for (const auto value : { 3, 6 })
            {
                EXPECT_CALL(calls, Call("legacy-step-constructed"));
                EXPECT_CALL(calls, Call("legacy-step-setup"));
                EXPECT_CALL(calls, Call("legacy-step:3"));
                EXPECT_CALL(calls, Call("member:" + std::to_string(value)));
                EXPECT_CALL(calls, Call("legacy-step-teardown"));
                EXPECT_CALL(calls, Call("legacy-step-destroyed"));
            }
            EXPECT_CALL(calls, Call("checked:6"));
            EXPECT_CALL(calls, Call("legacy-after-scenario"));
            EXPECT_CALL(calls, Call("after-all:6"));
            EXPECT_CALL(calls, Call("destroyed:6"));
        }
        Run(legacyScenario);
        Run(legacyScenario);
    }

    TEST_F(TestBindings, DryRunLoadsLegacyWrappersWithoutConstructingInvocationFixtures)
    {
        const testing::InSequence sequence;
        EXPECT_CALL(calls, Call("constructed"));
        EXPECT_CALL(calls, Call("loaded"));
        EXPECT_CALL(calls, Call("destroyed:0"));
        Run(legacyScenario, "--dry-run");
    }

    TEST_F(TestBindings, ListingDoesNotConstructLegacyInvocationFixtures)
    {
        Run(legacyScenario, "--list-scenarios");
    }

    TEST_F(TestBindings, NamedBindingSupportsFreeFunctionsAndLambdasWithoutObjectArgument)
    {
        const testing::InSequence sequence;
        EXPECT_CALL(calls, Call("constructed"));
        EXPECT_CALL(calls, Call("loaded"));
        EXPECT_CALL(calls, Call("before-all"));
        EXPECT_CALL(calls, Call("free-function"));
        EXPECT_CALL(calls, Call("zero-argument"));
        EXPECT_CALL(calls, Call("after-all:0"));
        EXPECT_CALL(calls, Call("destroyed:0"));
        Run("Feature: named binding\n  Scenario: no object argument\n"
            "    Given named binding free function\n"
            "    Then named binding zero-argument lambda\n");
    }

    TEST_F(TestBindings, RejectsInvalidUnusedDefinitionDuringDryRun)
    {
        invalidDefinition = true;
        const testing::InSequence sequence;
        EXPECT_CALL(calls, Call("constructed"));
        EXPECT_CALL(calls, Call("loaded"));
        EXPECT_CALL(calls, Call("destroyed:0"));
        const auto output = Run(twoScenarios, "--dry-run", EXIT_FAILURE);
        EXPECT_THAT(output, testing::HasSubstr("invalid unused binding {int}"));
    }

    TEST_F(TestBindings, CleansUpWhenLoadThrows)
    {
        loadFailure = true;
        const testing::InSequence sequence;
        EXPECT_CALL(calls, Call("constructed"));
        EXPECT_CALL(calls, Call("loaded"));
        EXPECT_CALL(calls, Call("destroyed:0"));
        const auto output = Run(twoScenarios, "--strict", EXIT_FAILURE);
        EXPECT_THAT(output, testing::HasSubstr("intentional Load failure"));
    }

    TEST_F(TestBindings, ReportsConstructorFailureAndCanRunAgain)
    {
        constructorFailure = true;
        const testing::InSequence sequence;
        EXPECT_CALL(calls, Call("constructed"));
        EXPECT_CALL(calls, Call("constructed"));
        EXPECT_CALL(calls, Call("loaded"));
        EXPECT_CALL(calls, Call("destroyed:0"));
        const auto output = Run(twoScenarios, "--strict", EXIT_FAILURE);
        EXPECT_THAT(output, testing::HasSubstr("intentional binding constructor failure"));
        constructorFailure = false;
        Run(twoScenarios, "--dry-run");
    }

    TEST_F(TestBindings, NestedStepUsesTheSameBinding)
    {
        const testing::InSequence sequence;
        EXPECT_CALL(calls, Call("constructed"));
        EXPECT_CALL(calls, Call("loaded"));
        EXPECT_CALL(calls, Call("before-all"));
        EXPECT_CALL(calls, Call("member:3"));
        EXPECT_CALL(calls, Call("member:6"));
        EXPECT_CALL(calls, Call("checked:6"));
        EXPECT_CALL(calls, Call("after-all:6"));
        EXPECT_CALL(calls, Call("destroyed:6"));
        Run("Feature: nested binding\n  Scenario: nested\n"
            "    Given binding receives 3\n"
            "    When binding calls a nested step\n"
            "    Then binding contains 6\n");
    }

    TEST_F(TestBindings, GenericSignatureAdapterHandlesOptionalRegexCapturesAndExecutionData)
    {
        const testing::InSequence sequence;
        EXPECT_CALL(calls, Call("constructed"));
        EXPECT_CALL(calls, Call("loaded"));
        EXPECT_CALL(calls, Call("before-all"));
        EXPECT_CALL(calls, Call("optional"));
        EXPECT_CALL(calls, Call("greeting:hello world"));
        EXPECT_CALL(calls, Call("doc-string"));
        EXPECT_CALL(calls, Call("after-all:0"));
        EXPECT_CALL(calls, Call("destroyed:0"));
        Run("Feature: binding arguments\n  Scenario: arguments\n"
            "    When binding optional\n"
            "    When binding greets world with \"hello\"\n"
            "    Then binding sees a doc string\n"
            "      \"\"\"\n      binding text\n      \"\"\"\n");
    }

    TEST_F(TestBindings, BodyFailureStillRunsAfterAllAndDestroysBinding)
    {
        const testing::InSequence sequence;
        EXPECT_CALL(calls, Call("constructed"));
        EXPECT_CALL(calls, Call("loaded"));
        EXPECT_CALL(calls, Call("before-all"));
        EXPECT_CALL(calls, Call("after-all:0"));
        EXPECT_CALL(calls, Call("destroyed:0"));
        const auto output = Run("Feature: binding failure\n  Scenario: failure\n    When binding fails\n", "--strict", EXIT_FAILURE);
        EXPECT_THAT(output, testing::HasSubstr("binding body failure"));
    }

    TEST_F(TestBindings, RepeatsRetainBindingStateAndSelectOverloadedMembers)
    {
        const testing::InSequence sequence;
        EXPECT_CALL(calls, Call("constructed"));
        EXPECT_CALL(calls, Call("loaded"));
        EXPECT_CALL(calls, Call("before-all"));
        EXPECT_CALL(calls, Call("member:3"));
        EXPECT_CALL(calls, Call("move-only"));
        EXPECT_CALL(calls, Call("member:6"));
        EXPECT_CALL(calls, Call("move-only"));
        EXPECT_CALL(calls, Call("after-all:6"));
        EXPECT_CALL(calls, Call("destroyed:6"));
        Run("Feature: repeating binding\n  Scenario: repeated\n"
            "    Given binding overload receives 3\n"
            "    Then binding owns a move-only capture\n",
            "--repeat=2");
    }

    TEST_F(TestBindings, RetryRetainsBindingState)
    {
        const testing::InSequence sequence;
        EXPECT_CALL(calls, Call("constructed"));
        EXPECT_CALL(calls, Call("loaded"));
        EXPECT_CALL(calls, Call("before-all"));
        EXPECT_CALL(calls, Call("retry:1"));
        EXPECT_CALL(calls, Call("retry:2"));
        EXPECT_CALL(calls, Call("after-all:2"));
        EXPECT_CALL(calls, Call("destroyed:2"));
        Run("Feature: retrying binding\n  Scenario: retried\n    When binding retries\n", "--retry=1");
    }

    TEST_F(TestBindings, SupportsFeatureAndStepHooks)
    {
        const testing::InSequence sequence;
        EXPECT_CALL(calls, Call("constructed"));
        EXPECT_CALL(calls, Call("loaded"));
        EXPECT_CALL(calls, Call("before-all"));
        EXPECT_CALL(calls, Call("before-feature"));
        EXPECT_CALL(calls, Call("before-step"));
        EXPECT_CALL(calls, Call("member:3"));
        EXPECT_CALL(calls, Call("after-step"));
        EXPECT_CALL(calls, Call("after-feature"));
        EXPECT_CALL(calls, Call("after-all:3"));
        EXPECT_CALL(calls, Call("destroyed:3"));
        Run("@binding-step\nFeature: binding hooks\n  Scenario: hooks\n    Given binding receives 3\n", "--feature-hooks");
    }

    TEST(BindingRegistration, LegacyMacrosEachLoadOneDefinition)
    {
        using cucumber_cpp::library::support::HookEntry;
        using cucumber_cpp::library::support::StepStringRegistration;
        using cucumber_cpp::library::util::HookType;
        std::vector<std::string> patterns;
        std::vector<HookType> hookTypes;
        for (const auto& descriptor : cucumber_cpp::library::support::DefinitionRegistration::Instance().GetBindings())
        {
            if (std::string_view{ descriptor.location.file_name() } != __FILE__)
            {
                continue;
            }
            const auto instance = descriptor.factory();
            cucumber_cpp::library::support::BindingSession session;
            instance->LoadInto(session);
            for (const auto& entry : session.Entries())
            {
                if (const auto* step = std::get_if<StepStringRegistration::Entry>(&entry))
                {
                    if (step->regex == "legacy binding receives {int}")
                    {
                        EXPECT_EQ(session.Entries().size(), 1);
                        patterns.push_back(step->regex);
                    }
                }
                else if (const auto& hook = std::get<HookEntry>(entry); hook.expression == "@legacy-binding")
                {
                    EXPECT_EQ(session.Entries().size(), 1);
                    hookTypes.push_back(hook.type);
                }
            }
        }
        EXPECT_THAT(patterns, testing::ElementsAre("legacy binding receives {int}"));
        EXPECT_THAT(hookTypes, testing::ElementsAre(HookType::before, HookType::after));
    }

    TEST(BindingRegistration, RejectsRegistrationOutsideLoad)
    {
        struct ManualBinding : cucumber_cpp::Binding<ManualBinding>
        {
            void Load()
            {}
        };

        ManualBinding binding;
        EXPECT_THROW(binding.Given("not loading", []() {}), std::logic_error);
        EXPECT_THROW(binding.BeforeAll([]() {}), std::logic_error);
    }

    TEST(BindingRegistration, KeepsHookTextBuiltInsideLoad)
    {
        struct RuntimeTagBinding : cucumber_cpp::Binding<RuntimeTagBinding>
        {
            void Load()
            {
                const std::string tag = "@runtime-" + std::to_string(1);
                const std::string name = "runtime " + std::string{ "hook" };
                BeforeScenario([]() {}, { tag, name });
            }
        };

        std::unique_ptr<cucumber_cpp::library::support::BindingInstance> instance = std::make_unique<RuntimeTagBinding>();
        cucumber_cpp::library::support::BindingSession session;
        instance->LoadInto(session);

        ASSERT_EQ(session.Entries().size(), 1);
        const auto& hook = std::get<cucumber_cpp::library::support::HookEntry>(session.Entries().front());
        EXPECT_EQ(hook.expression, "@runtime-1");
        EXPECT_EQ(hook.name, "runtime hook");
    }

    TEST(BindingRegistration, StepsCarryTheirArgumentTypes)
    {
        struct TypedBinding : cucumber_cpp::Binding<TypedBinding>
        {
            void Load()
            {
                Given("typed binding receives {int} and {word}", [](cucumber_cpp::StepContext&, std::optional<std::int32_t>, const std::string&) {});
            }
        };

        std::unique_ptr<cucumber_cpp::library::support::BindingInstance> instance = std::make_unique<TypedBinding>();
        cucumber_cpp::library::support::BindingSession session;
        instance->LoadInto(session);

        ASSERT_THAT(session.Entries(), testing::SizeIs(1));
        const auto& step = std::get<cucumber_cpp::library::support::StepStringRegistration::Entry>(session.Entries().front());
        EXPECT_THAT(step.argumentTypes, testing::Optional(testing::ElementsAre(testing::Eq(std::type_index{ typeid(std::int32_t) }), testing::Eq(std::type_index{ typeid(std::string) }))));
    }

    TEST(BindingRegistration, ValidatesOnlyStepsWithArgumentTypes)
    {
        struct MismatchedBinding : cucumber_cpp::Binding<MismatchedBinding>
        {
            void Load()
            {
                Given("mismatched binding receives {int}", [](const std::string&) {});
            }
        };

        cucumber::cucumber_expressions::ParameterRegistry parameters{ {} };
        std::unique_ptr<cucumber_cpp::library::support::BindingInstance> instance = std::make_unique<MismatchedBinding>();
        cucumber_cpp::library::support::BindingSession session;
        session.Add(cucumber_cpp::library::support::StepStringRegistration::Entry{ cucumber_cpp::library::support::StepType::given, "legacy step receives {int}", {}, cucumber::cucumber_expressions::SourceLocation::current() });
        const auto validate = [&session, &parameters]
        {
            session.Validate(parameters);
        };

        EXPECT_THAT(validate, testing::Not(testing::Throws<std::exception>()));

        instance->LoadInto(session);

        EXPECT_THAT(validate, testing::ThrowsMessage<std::runtime_error>(testing::AllOf(
                                  testing::StartsWith("Binding step at " + std::string{ __FILE__ } + ":"),
                                  testing::HasSubstr(" for pattern 'mismatched binding receives {int}': parameter 1 {int}: expected int, actual "))));
    }

    TEST(BindingCallable, AcceptsMemberFunctionsWithEveryQualifier)
    {
        struct Members
        {
            void Plain(std::int32_t number, const std::string& text);
            void Const(std::int32_t number, const std::string& text) const;
            void Noexcept(std::int32_t number, const std::string& text) noexcept;
            void ConstNoexcept(std::int32_t number, const std::string& text) const noexcept;
            void LvalueRef(std::int32_t number, const std::string& text) &;
            void ConstLvalueRef(std::int32_t number, const std::string& text) const&;
            void LvalueRefNoexcept(std::int32_t number, const std::string& text) & noexcept;
            void ConstLvalueRefNoexcept(std::int32_t number, const std::string& text) const& noexcept;
        };

        const auto numberAndText = testing::ElementsAre(testing::Eq(std::type_index{ typeid(std::int32_t) }), testing::Eq(std::type_index{ typeid(std::string) }));
        EXPECT_THAT((cucumber_cpp::library::detail::ArgumentTypes<cucumber_cpp::StepContext, decltype(&Members::Plain)>()), numberAndText);
        EXPECT_THAT((cucumber_cpp::library::detail::ArgumentTypes<cucumber_cpp::StepContext, decltype(&Members::Const)>()), numberAndText);
        EXPECT_THAT((cucumber_cpp::library::detail::ArgumentTypes<cucumber_cpp::StepContext, decltype(&Members::Noexcept)>()), numberAndText);
        EXPECT_THAT((cucumber_cpp::library::detail::ArgumentTypes<cucumber_cpp::StepContext, decltype(&Members::ConstNoexcept)>()), numberAndText);
        EXPECT_THAT((cucumber_cpp::library::detail::ArgumentTypes<cucumber_cpp::StepContext, decltype(&Members::LvalueRef)>()), numberAndText);
        EXPECT_THAT((cucumber_cpp::library::detail::ArgumentTypes<cucumber_cpp::StepContext, decltype(&Members::ConstLvalueRef)>()), numberAndText);
        EXPECT_THAT((cucumber_cpp::library::detail::ArgumentTypes<cucumber_cpp::StepContext, decltype(&Members::LvalueRefNoexcept)>()), numberAndText);
        EXPECT_THAT((cucumber_cpp::library::detail::ArgumentTypes<cucumber_cpp::StepContext, decltype(&Members::ConstLvalueRefNoexcept)>()), numberAndText);
    }
}
