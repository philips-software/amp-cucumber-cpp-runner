# Getting started

This page creates a small test runner executable from scratch. The repository's
[`example/`](https://github.com/philips-software/amp-cucumber-cpp-runner/tree/main/example) folder
contains a larger, working project that shows most features.

## Add the library to your project

Use CMake's `FetchContent`. Setting `CCR_FETCH_DEPS` makes the library fetch its own third-party
dependencies as well:

```cmake
cmake_minimum_required(VERSION 3.25)
project(my_tests LANGUAGES CXX)

include(FetchContent)

FetchContent_Declare(cucumber_cpp
    GIT_REPOSITORY https://github.com/philips-software/amp-cucumber-cpp-runner.git
    GIT_TAG main
)

set(CCR_FETCH_DEPS On CACHE BOOL "Fetch amp-cucumber-cpp-runner dependencies")
FetchContent_MakeAvailable(cucumber_cpp)

add_executable(my_test_runner
    Main.cpp
    steps/Steps.cpp
)

target_link_libraries(my_test_runner PRIVATE cucumber_cpp.runner)
```

Adding the repository as a git submodule and calling `add_subdirectory()` works as well. Pin
`GIT_TAG` to a release tag for reproducible builds.

!!! note
    Without `CCR_FETCH_DEPS` the dependencies have to be installed on your system. See
    [dependencies](#dependencies) below.

## Write a feature

Create `features/cucumbers.feature`:

```gherkin
Feature: Eating cucumbers

    Scenario: Eat some cucumbers
        Given there are 12 cucumbers
        When I eat 5 cucumbers
        Then I should have 7 cucumbers
```

## Write the steps

Create `steps/Steps.cpp`. Every step body has access to a `context` in which you can share data
between steps:

```cpp
#include "cucumber_cpp/Steps.hpp"
#include "gmock/gmock.h"
#include <cstdint>

GIVEN("there are {int} cucumbers", (std::int32_t count))
{
    context.InsertAt("cucumbers", count);
}

WHEN("I eat {int} cucumbers", (std::int32_t eaten))
{
    context.Get<std::int32_t>("cucumbers") -= eaten;
}

THEN("I should have {int} cucumbers", (std::int32_t expected))
{
    EXPECT_THAT(context.Get<std::int32_t>("cucumbers"), testing::Eq(expected));
}
```

## Write the runner

Create `Main.cpp`. The `Application` parses the command line, discovers the registered steps and
hooks, and runs the features:

```cpp
#include "cucumber_cpp/CucumberCpp.hpp"

int main(int argc, char** argv)
{
    cucumber_cpp::Application application{};

    return application.Run(argc, argv);
}
```

## Run it

```sh
cmake -B build
cmake --build build
./build/my_test_runner --format pretty -- features
```

See [Running tests](guide/running.md) for all command line options.

## Dependencies

The library requires [fmt](https://github.com/fmtlib/fmt) (v10 or newer),
[CLI11](https://github.com/CLIUtils/CLI11), [nlohmann/json](https://github.com/nlohmann/json) and
[GoogleTest](https://github.com/google/googletest),
plus the first-party Cucumber libraries (messages, gherkin, tag-expressions, cucumber-expressions,
query and pretty-formatter).

[abseil-cpp](https://github.com/abseil/abseil-cpp) and [RE2](https://github.com/google/re2) are
optional but recommended: RE2 generally provides better performance and behavior than `std::regex`
for Cucumber expressions.

Using CPM is the easiest way to get all of them: set `CCR_FETCH_DEPS` to `On`. To also fetch abseil
and RE2, set `CCR_USE_RE2` to `On` as well. The remaining options are listed below.

The following CMake options are available:

| Option                    | Default | Description                                                    |
|---------------------------|---------|----------------------------------------------------------------|
| `CCR_FETCH_DEPS`          | `Off`   | Fetch third-party dependencies via `FetchContent`.             |
| `CCR_BUILD_TESTS`         | `Off`   | Build the unit and integration tests.                          |
| `CCR_BUILD_EXAMPLES`      | `Off`   | Build the example projects.                                    |
| `CCR_ENABLE_COVERAGE`     | `Off`   | Enable compiler flags for coverage measurements.               |
| `CCR_ENABLE_SANITIZERS`   | `Off`   | Enable the address and undefined behaviour sanitizers (GCC).   |
| `CCR_ENABLE_TIME_PROFILE` | `Off`   | Enable compiler time-trace profiling flags (Clang).            |
| `CCR_USE_RE2`             | `On`    | Use RE2 for Cucumber expressions (`abseil-cpp` and `re2`).     |
