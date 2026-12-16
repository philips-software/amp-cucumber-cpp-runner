#include "cucumber_cpp/Steps.hpp"
#include <string>

namespace
{
    struct Path
    {
        explicit Path(const char* path)
            : path{ path }
        {}

        const char* path;
    };
}

PARAMETER(Path, ("path", "([a-z]+)"), (const std::string& path))
{
    return Path{ path.c_str() };
}

GIVEN("given this takes a path: {path}", (const Path& path))
{
}
