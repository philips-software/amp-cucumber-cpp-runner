#ifndef HELPER_THEME_HPP
#define HELPER_THEME_HPP

#include "cucumber/messages/TestStepResultStatus.hpp"
#include "fmt/color.h"
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace cucumber_cpp::library::formatter::helper
{
    struct Theme
    {
        std::optional<fmt::text_style> attachment{};

        struct
        {
            std::optional<fmt::text_style> all{};
            std::optional<fmt::text_style> border{};
            std::optional<fmt::text_style> content{};
        } dataTable;

        struct
        {
            std::optional<fmt::text_style> all{};
            std::optional<fmt::text_style> content{};
            std::optional<fmt::text_style> delimiter{};
            std::optional<fmt::text_style> mediaType{};
        } docString;

        struct
        {
            std::optional<fmt::text_style> all{};
            std::optional<fmt::text_style> keyword{};
            std::optional<fmt::text_style> name{};
        } feature;

        std::optional<fmt::text_style> location{};

        struct
        {
            std::optional<fmt::text_style> all{};
            std::optional<fmt::text_style> keyword{};
            std::optional<fmt::text_style> name{};
        } rule;

        struct
        {
            std::optional<fmt::text_style> all{};
            std::optional<fmt::text_style> keyword{};
            std::optional<fmt::text_style> name{};
            std::optional<fmt::text_style> attempt{};
        } scenario;

        struct
        {
            std::optional<std::map<cucumber::messages::TestStepResultStatus, fmt::text_style, std::less<>>> all{};
            std::optional<std::map<cucumber::messages::TestStepResultStatus, std::string, std::less<>>> icon{};
            std::optional<std::map<cucumber::messages::TestStepResultStatus, std::string, std::less<>>> progress{};

            fmt::text_style All(cucumber::messages::TestStepResultStatus status, fmt::text_style defaultStyle = {}) const
            {
                if (all && all->count(status) != 0)
                {
                    return all->at(status);
                }
                return defaultStyle;
            }

            std::string Icon(cucumber::messages::TestStepResultStatus status, std::string defaultIcon = {}) const
            {
                if (icon && icon->count(status) != 0)
                {
                    return icon->at(status);
                }
                return defaultIcon;
            }

            std::string Progress(cucumber::messages::TestStepResultStatus status, std::string defaultProgress = {}) const
            {
                if (progress && progress->count(status) != 0)
                {
                    return progress->at(status);
                }
                return defaultProgress;
            }
        } status{};

        struct
        {
            std::optional<fmt::text_style> argument{};
            std::optional<fmt::text_style> keyword{};
            std::optional<fmt::text_style> text{};
        } step;

        std::optional<fmt::text_style> tag{};

        struct
        {
            std::string bullet{ " " };
        } symbol;

        struct
        {
            std::string cornerTopLeft{ "|" };
            std::string cornerTopRight{ "|" };
            std::string cornerBottomLeft{ "|" };
            std::string cornerBottomRight{ "|" };

            std::string edgeTopT{ "|" };
            std::string edgeBottomT{ "|" };
            std::string edgeLeftT{ "|" };
            std::string edgeRightT{ "|" };

            std::string dash{ "-" };
            std::string vertical{ "|" };

            std::string cross{ "+" };
        } table;
    };

    Theme CreateEmptyTheme();
    Theme CreateCucumberTheme();
    Theme CreatePlainTheme();

    Theme CreateTheme(std::string_view name);

    std::string Unstyled(const std::string& str);
}

#endif
