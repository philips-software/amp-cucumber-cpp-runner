#ifndef CUCUMBER_CPP_HOOKREGISTRY_HPP
#define CUCUMBER_CPP_HOOKREGISTRY_HPP

#include "cucumber/cucumber-expressions/SourceLocation.hpp"
#include "cucumber/tag-expressions/Model.hpp"
#include "cucumber_cpp/library/util/HookData.hpp"
#include "cucumber_cpp/library/util/HookFactory.hpp"
#include <cstdint>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace cucumber_cpp::library::support
{
    struct GlobalHook
    {
        std::string_view name;
        std::int32_t order{ 0 };
    };

    struct Hook
    {
        std::string_view expression;
        std::string_view name;
        std::int32_t order{ 0 };
    };

    struct HookEntry
    {
        HookEntry(util::HookType type, GlobalHook hook, util::HookFactory factory, cucumber::cucumber_expressions::SourceLocation sourceLocation)
            : type{ type }
            , expression{ std::nullopt }
            , name{ hook.name.empty() ? std::nullopt : std::make_optional(hook.name) }
            , order{ hook.order }
            , factory{ std::move(factory) }
            , sourceLocation{ sourceLocation }
        {}

        HookEntry(util::HookType type, Hook hook, util::HookFactory factory, cucumber::cucumber_expressions::SourceLocation sourceLocation)
            : type{ type }
            , expression{ hook.expression.empty() ? std::nullopt : std::make_optional(hook.expression) }
            , name{ hook.name.empty() ? std::nullopt : std::make_optional(hook.name) }
            , order{ hook.order }
            , factory{ std::move(factory) }
            , sourceLocation{ sourceLocation }
        {}

        [[nodiscard]] util::HookData Data() const
        {
            return { id, type, expression, name, sourceLocation };
        }

        util::HookType type;
        std::optional<std::string_view> expression;
        std::optional<std::string_view> name;
        std::int32_t order;
        util::HookFactory factory;
        cucumber::cucumber_expressions::SourceLocation sourceLocation;
        std::string id{ "unassigned" };
    };

    struct HookRegistry
    {
        struct Definition
        {
            explicit Definition(const HookEntry& entry);

            const HookEntry& entry;
            std::unique_ptr<cucumber::tag_expressions::Expression> tagExpression;
        };

        [[nodiscard]] std::vector<std::string> FindIds(util::HookType hookType, const std::set<std::string, std::less<>>& tags = {}) const;
        [[nodiscard]] const Definition& GetDefinitionById(const std::string& id) const;

        // The entry must outlive the registry; it is referenced, not copied.
        void Register(const HookEntry& entry);

    private:
        // Registration order defines hook order; ids are opaque lookup keys.
        std::list<Definition> registry;
        std::map<std::string_view, const Definition*, std::less<>> idToDefinitionMap;
    };
}

#endif
