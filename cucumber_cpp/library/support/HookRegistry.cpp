#include "cucumber_cpp/library/support/HookRegistry.hpp"
#include "cucumber/tag-expressions/Parser.hpp"
#include "cucumber_cpp/library/util/HookData.hpp"
#include <functional>
#include <set>
#include <string>
#include <vector>

namespace cucumber_cpp::library::support
{
    HookRegistry::Definition::Definition(const HookEntry& entry)
        : entry{ entry }
        , tagExpression{ cucumber::tag_expressions::Parse(entry.expression.value_or("")) }
    {}

    std::vector<std::string> HookRegistry::FindIds(util::HookType hookType, const std::set<std::string, std::less<>>& tags) const
    {
        std::vector<std::string> ids;
        for (const auto& definition : registry)
        {
            if (definition.entry.type == hookType && definition.tagExpression->Evaluate(tags))
            {
                ids.push_back(definition.entry.id);
            }
        }

        return ids;
    }

    const HookRegistry::Definition& HookRegistry::GetDefinitionById(const std::string& id) const
    {
        return *idToDefinitionMap.at(id);
    }

    void HookRegistry::Register(const HookEntry& entry)
    {
        if (idToDefinitionMap.find(entry.id) != idToDefinitionMap.end())
        {
            return;
        }

        const auto& definition = registry.emplace_back(entry);
        idToDefinitionMap.emplace(definition.entry.id, &definition);
    }
}
