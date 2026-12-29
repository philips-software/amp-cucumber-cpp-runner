# amp-cucumber-cpp-runner

[Cucumber](https://github.com/cucumber) is a tool for running automated tests written in plain
language. Because they're written in plain language, they can be read by anyone on your team.
Because they can be read by anyone, you can use them to help improve communication, collaboration
and trust on your team.

This is a C++ implementation of Cucumber. You write your scenarios in Gherkin and your step
definitions, hooks and parameter types in C++. It is a library to consume from your own CMake
project and does not ship an executable of itself.

```cpp
#include "cucumber_cpp/Steps.hpp"

#include <cstdint>

GIVEN("there are {int} cucumbers", (std::int32_t count))
{
    context.InsertAt("cucumbers", count);
}
```

## Where to go next

- [Getting started](getting-started.md): add the library to a CMake project and run your first
  scenario.
- Guide: how to write [steps](guide/steps.md), [parameter types](guide/parameters.md),
  [hooks](guide/hooks.md), use the [context and fixtures](guide/context.md), [run your
  tests](guide/running.md) and load [plugins](guide/plugins.md).
- [API reference](reference/api_reference/mrdocs/index.html): generated from the public headers.
- [Writing documentation](contributing/documentation.md): how this site is built.

## Requirements

- A C++ compiler that supports C++17.
- CMake 3.25 or higher.

The library is built and unit tested in CI with:

- Linux (Ubuntu 24.04): GCC 12, GCC 13, Clang 16 and Clang 17.
- Linux (Ubuntu 26.04): GCC 14, GCC 15, Clang 21 and Clang 22.
- macOS: Apple Clang.
- Windows: MSVC.
- Windows, cross-compiled on Linux with clang-cl (Windows SDK 10.0.26100) and run with wine.

The list follows the build matrices in the
[workflows](https://github.com/philips-software/amp-cucumber-cpp-runner/tree/main/.github/workflows)
of the repository.
