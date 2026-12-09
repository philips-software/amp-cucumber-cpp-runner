#ifndef UTIL_TRANSFORM_TAG_HPP
#define UTIL_TRANSFORM_TAG_HPP

#include "cucumber/messages/Tag.hpp"
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace cucumber_cpp::library::util
{
    std::set<std::string, std::less<>> TransformTags(const std::vector<cucumber::messages::Tag>& tags);
}

#endif
