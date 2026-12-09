
#include "cucumber_cpp/library/util/TransformTag.hpp"
#include "cucumber/messages/Tag.hpp"
#include <algorithm>
#include <functional>
#include <iterator>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace cucumber_cpp::library::util
{
    std::set<std::string, std::less<>> TransformTags(const std::vector<cucumber::messages::Tag>& tags)
    {
        std::set<std::string, std::less<>> tagNames;
        std::transform(tags.begin(), tags.end(), std::inserter(tagNames, tagNames.end()), [](const auto& tag) -> const std::string&
            {
                return tag.name;
            });
        return tagNames;
    }
}
