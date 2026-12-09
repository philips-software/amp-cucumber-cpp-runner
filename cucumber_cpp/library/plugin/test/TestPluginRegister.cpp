#include "cucumber_cpp/library/plugin/PluginExport.hpp"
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
