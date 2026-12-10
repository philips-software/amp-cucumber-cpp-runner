#include "cucumber_cpp/Steps.hpp"
#include <filesystem>
#include <fstream>
#include <gmock/gmock.h>
#include <ios>

namespace
{
    const std::filesystem::path compatibilityPath = std::filesystem::path{ __FILE__ }.parent_path();
}

HOOK_BEFORE_SCENARIO()
{
    std::ifstream svgFile{ compatibilityPath / "cucumber.svg", std::ios::binary };
    Attach(svgFile, "image/svg+xml");
}

WHEN(R"(a step passes)")
{
    // no-op
}

HOOK_AFTER_SCENARIO()
{
    std::ifstream svgFile{ compatibilityPath / "cucumber.svg", std::ios::binary };
    Attach(svgFile, "image/svg+xml");
}
