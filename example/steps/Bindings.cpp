#include "cucumber_cpp/Bindings.hpp"
#include "gtest/gtest.h"
#include <cstdint>

namespace
{
    struct Counter
    {
        void Add(std::int32_t amount)
        {
            value += amount;
        }

        std::int32_t value{ 0 };
    };
}

BINDING_F(Counter)
{
    BeforeScenario([this]()
        {
            value = 10;
        },
        { "@start:10" });

    BeforeScenario([this]()
        {
            value = 20;
        },
        { "@start:20" });

    Given("the binding counter increases by {int}", &Counter::Add);

    Then("the binding counter is {int}", [this](std::int32_t expected)
        {
            ASSERT_EQ(value, expected) << "data";
        });
}
