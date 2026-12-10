#ifndef UTIL_TRANSFORM_PICKLE_TAG_HPP
#define UTIL_TRANSFORM_PICKLE_TAG_HPP

#include "cucumber/messages/PickleTag.hpp"
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace cucumber_cpp::library::util
{
    std::set<std::string, std::less<>> TransformPickleTags(const std::vector<cucumber::messages::PickleTag>& tags);
}

#endif
