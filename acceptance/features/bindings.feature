Feature: Run-scoped bindings in plugins

    Scenario: Binding members, lambdas and hooks share state across runs
        Given a file named "binding.feature" with:
            """
@legacy-plugin-binding
Feature: Plugin binding
    Scenario: First
        Given plugin legacy receives 3
        And plugin legacy receives 3
        Given plugin binding receives 3
        When plugin binding adds 3
        Then plugin binding contains 16
        And plugin binding receives flight AMS
    Scenario: Second
        Then plugin binding contains 16
            """
        Given a library named "bindings" with:
            """
#include "cucumber_cpp/Bindings.hpp"
#include "gtest/gtest.h"
#include <cstdint>
#include <iostream>
#include <string>

struct Flight
{
    std::string code;
};

PARAMETER(Flight, ("bindingflight", "[A-Z]{3}", true), (const std::string& code))
{
    return Flight{code};
}

struct Fixture
{
    void Receive(std::int32_t amount) { value += amount; }
    void Receive(const Flight& flight) { EXPECT_EQ(flight.code, "AMS"); }
    std::int32_t value{0};
};

struct LegacyFixture : cucumber_cpp::StepBase
{
    using StepBase::StepBase;
    std::int32_t value{0};
};

GIVEN_F(LegacyFixture, "plugin legacy receives {int}", (std::int32_t amount))
{
    EXPECT_EQ(value, 0);
    value += amount;
    EXPECT_EQ(value, 3);
}

HOOK_AFTER_SCENARIO("@legacy-plugin-binding")
{
    std::cout << "legacy plugin hook\n";
}

BINDING_F(Fixture)
{
    BeforeAll([this]() { EXPECT_EQ(value, 0); value = 10; });
    Given("plugin binding receives {int}", static_cast<void(Fixture::*)(std::int32_t)>(&Fixture::Receive));
    When("plugin binding adds {int}", [this](std::int32_t amount) { value += amount; });
    Then("plugin binding contains {int}", [this](std::int32_t expected) { EXPECT_EQ(value, expected); });
    Given("plugin binding receives flight {bindingflight}", static_cast<void(Fixture::*)(const Flight&)>(&Fixture::Receive));
    AfterAll([this]() { EXPECT_EQ(value, 16); std::cout << "binding completed\n"; });
}
            """
        Given an executable named "binding-host" with:
            """
#include "cucumber_cpp/CucumberCpp.hpp"
int main(int argc, char** argv)
{
    for (int run = 0; run < 2; ++run)
    {
        cucumber_cpp::Application application{};
        const auto result = application.Run(argc, argv);
        if (result != 0)
        {
            return result;
        }
    }
    return 0;
}
            """
        When I run the executable "binding-host" with arguments:
            | --load |
            | . |
            | -- |
            | . |
        Then it passes
        And the output contains "binding completed"
        And the output contains "legacy plugin hook"

    Scenario: Dry-run loads binding definitions without executing bodies
        Given a file named "binding.feature" with:
            """
Feature: Dry binding
    Scenario: Not executed
        Given dry binding 3
            """
        Given a library named "dry-bindings" with:
            """
#include "cucumber_cpp/Bindings.hpp"
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <type_traits>
BINDING(DryBinding)
{
    static_assert(std::is_same_v<decltype(this), DryBinding*>);
    std::cout << "binding loaded\n";
    Given("dry binding {int}", cucumber_cpp::WithSignature<void(std::int32_t)>([](auto) {
        throw std::runtime_error{"step must not run"};
    }));
    BeforeAll([]() { throw std::runtime_error{"before-all must not run"}; });
    AfterAll([]() { throw std::runtime_error{"after-all must not run"}; });
}
            """
        When I run cucumber-cpp-runner with "dry-bindings" and arguments:
            | --dry-run |
            | -- |
            | . |
        Then it passes
        And the output contains "binding loaded"

    Scenario: Invalid unused binding signatures fail even in dry-run
        Given a file named "binding.feature" with:
            """
Feature: Invalid binding
    Scenario: Not executed
        Given valid binding
            """
        Given a library named "invalid-bindings" with:
            """
#include "cucumber_cpp/Bindings.hpp"
#include <string>
BINDING(InvalidBinding)
{
    Given("valid binding", []() {});
    Given("unused invalid binding {int}", [](const std::string&) {});
}
            """
        When I run cucumber-cpp-runner with "invalid-bindings" and arguments:
            | --dry-run |
            | -- |
            | . |
        Then it fails
        And the output contains "unused invalid binding {int}"
