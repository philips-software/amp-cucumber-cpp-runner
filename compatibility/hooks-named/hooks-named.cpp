#include "cucumber_cpp/Steps.hpp"
#include <gmock/gmock.h>

HOOK_BEFORE_SCENARIO("", "A named before hook")
{
    // no-op
}

WHEN(R"(a step passes)")
{
    // no-op
}

HOOK_AFTER_SCENARIO("", "A named after hook")
{
    // no-op
}
