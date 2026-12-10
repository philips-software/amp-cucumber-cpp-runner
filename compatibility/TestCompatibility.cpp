#include "BaseCompatibility.hpp"
#include "cucumber_cpp/library/plugin/DynamicLibrary.hpp"
#include "gtest/gtest.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

namespace compatibility
{
    namespace
    {
        std::vector<KitInfo> DiscoverKits()
        {
            std::vector<KitInfo> kits;

            const std::filesystem::path sourceDir{ COMPAT_SOURCE_DIR };
            const std::filesystem::path featuresDir{ COMPAT_FEATURES_DIR };
            const std::filesystem::path buildDir{ COMPAT_BUILD_DIR };
            const std::filesystem::path pluginDir{ COMPAT_PLUGIN_DIR };

            for (const auto& entry : std::filesystem::directory_iterator{ featuresDir })
            {
                if (!entry.is_directory())
                    continue;

                const auto name = entry.path().filename().string();
                const auto kitSourceDir = sourceDir / name;
                const auto ndjsonFile = entry.path() / (name + ".ndjson");

                if (!std::filesystem::exists(ndjsonFile))
                    continue;

                const auto pluginName = "compatibility." + name + ".plugin" + std::string{ cucumber_cpp::library::plugin::DynamicLibrary::PlatformExtension() };
                const auto pluginPath = pluginDir / pluginName;

                std::vector<std::string> extraArgs;
                const auto argsFile = kitSourceDir / (name + ".arguments.txt");
                if (std::filesystem::exists(argsFile))
                {
                    std::ifstream ifs{ argsFile };
                    std::string arg;
                    while (ifs >> arg)
                        extraArgs.push_back(arg);
                }

                KitInfo kit{};
                kit.name = name;
                kit.sourceDir = kitSourceDir;
                kit.featureDir = entry.path();
                kit.buildDir = buildDir / "compatibility" / name;
                kit.ndjsonFile = ndjsonFile;
                kit.pluginPath = pluginPath;
                kit.extraArgs = std::move(extraArgs);
                kit.hasPlugin = std::filesystem::exists(kitSourceDir / (name + ".cpp"));
                kits.push_back(std::move(kit));
            }

            std::sort(kits.begin(), kits.end(), [](const KitInfo& lhs, const KitInfo& rhs)
                {
                    return lhs.name < rhs.name;
                });
            return kits;
        }

        std::string KitInfoToName(const testing::TestParamInfo<KitInfo>& info)
        {
            auto name = info.param.name;
            std::replace(name.begin(), name.end(), '-', '_');
            return name;
        }

        class CompatibilityTest : public testing::TestWithParam<KitInfo>
        {};
    }

    TEST_P(CompatibilityTest, Kit)
    {
        const auto& kit = GetParam();

        if (!kit.hasPlugin)
            GTEST_SKIP() << "No plugin for kit: " << kit.name;

        RunDevkit(kit);
    }

    INSTANTIATE_TEST_SUITE_P(
        Compatibility,
        CompatibilityTest,
        testing::ValuesIn(DiscoverKits()),
        KitInfoToName);
}
