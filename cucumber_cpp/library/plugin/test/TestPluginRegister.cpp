#include "cucumber_cpp/library/plugin/PluginExport.hpp"
#include "cucumber_cpp/library/support/DefinitionRegistration.hpp"
#include "cucumber_cpp/library/util/Duration.hpp"
#include <cstdint>
#include <gmock/gmock.h>
#include <gtest/gtest.h>

extern "C" void ccr_register(cucumber_cpp::library::plugin::PluginHostContext* context);

namespace cucumber_cpp::library::plugin
{
    TEST(PluginRegister, ignores_null_context)
    {
        EXPECT_NO_THROW(ccr_register(nullptr));
    }

    TEST(PluginRegister, ignores_abi_version_mismatch)
    {
        PluginHostContext context{};
        context.abiVersion = static_cast<std::uint32_t>(pluginAbiVersion + 1);
        context.structSize = static_cast<std::uint32_t>(sizeof(PluginHostContext));

        EXPECT_NO_THROW(ccr_register(&context));
    }

    TEST(PluginRegister, ignores_legacy_abi_version)
    {
        EXPECT_EQ(pluginAbiVersion, 2u);

        util::StopWatchHighResolutionClock pluginStopwatch;
        util::StopWatchHighResolutionClock hostStopwatch;
        util::Stopwatch::SetInstance(pluginStopwatch);

        PluginHostContext context{};
        context.abiVersion = 1;
        context.structSize = static_cast<std::uint32_t>(sizeof(PluginHostContext));
        context.registration = &support::DefinitionRegistration::Instance();
        context.stopwatch = &hostStopwatch;

        ccr_register(&context);

        EXPECT_EQ(&util::Stopwatch::Instance(), &pluginStopwatch);
    }

    TEST(PluginRegister, ignores_undersized_context)
    {
        PluginHostContext context{};
        context.abiVersion = pluginAbiVersion;
        context.structSize = static_cast<std::uint32_t>(sizeof(PluginHostContext) - 1);

        EXPECT_NO_THROW(ccr_register(&context));
    }

    TEST(PluginRegister, ignores_null_registration)
    {
        PluginHostContext context{};
        context.abiVersion = pluginAbiVersion;
        context.structSize = static_cast<std::uint32_t>(sizeof(PluginHostContext));
        context.registration = nullptr;

        EXPECT_NO_THROW(ccr_register(&context));
    }
}
