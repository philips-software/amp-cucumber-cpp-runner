# Plugins

A plugin is a shared library (`.so`, `.dylib` or `.dll`) that contains steps, hooks and parameter
types. The runner loads it at start-up with `--load`. This lets you compile your test code
independently of the runner executable, and load only the parts you need for a given run.

Plugin source files are written exactly like statically linked ones: they use the same `STEP`,
`HOOK_*`, `PARAMETER` and `PARAMETER_MAP` macros.

```cpp
#include "cucumber_cpp/Steps.hpp"

#include <string>

GIVEN("the greeter says {string}", (std::string greeting))
{
    context.InsertAt("greeting", greeting);
}
```

## Building a plugin

The `ccr_add_plugin` CMake function creates the plugin target. It takes the target name and,
optionally, the sources:

```cmake
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(${cucumber_cpp_SOURCE_DIR}/cmake/ccr_add_plugin.cmake)

ccr_add_plugin(my_plugin steps/PluginSteps.cpp)
```

!!! note
    Enable `CMAKE_POSITION_INDEPENDENT_CODE` in your own project before calling `ccr_add_plugin`.
    The setting inside the library's own `CMakeLists.txt` does not reach your project, and without
    it linking the plugin fails with a relocation error against `PluginRegister.cpp`.

The function:

- creates a `MODULE` library without the `lib` prefix,
- takes the include directories of `cucumber_cpp` so the macros and their dependencies are found,
- adds the entry point (`ccr_register`) the runner uses to validate the library, so you do not have
  to write it yourself,
- does **not** link the `cucumber_cpp` libraries on Linux and macOS. The plugin resolves those
  symbols from the runner executable at load time.

The runner executable has to export those symbols. Set `ENABLE_EXPORTS` on it, and link the
libraries as whole archives with `ccr_link_whole_archive`, which the library defines once it is
added to your project:

```cmake
set_target_properties(my_test_runner PROPERTIES ENABLE_EXPORTS ON)
ccr_link_whole_archive(my_test_runner)
```

`ENABLE_EXPORTS` only exports what is linked into the runner, and the linker leaves out the parts
of the static libraries that the runner itself does not use. A runner without hooks of its own, for
example, lacks the hook support that a plugin with hooks needs, and loading that plugin fails with
unresolved symbols. On Windows `ccr_link_whole_archive` does nothing, because the plugin links
against the import library of the runner.

## Loading plugins

`--load` accepts files and directories. A directory is scanned for libraries with the extension of
the current platform, which are loaded in sorted order.

```sh
my_test_runner --load ./plugins/my_plugin.so -- ./features
my_test_runner --load ./plugins -- ./features
```

Parameter types from all loaded plugins are registered first, then the steps, then the hooks. A
step in the runner executable can therefore use a parameter type that is defined in a plugin.

## Platform differences

| Platform | Library  | How the plugin finds the runner's symbols                              |
|----------|----------|------------------------------------------------------------------------|
| Linux    | `.so`    | Symbols resolve from the executable at load time.                      |
| macOS    | `.dylib` | Linked with `-undefined dynamic_lookup`, resolved from the executable. |
| Windows  | `.dll`   | Links against the import library of the runner executable.             |

The [plugin architecture document](https://github.com/philips-software/amp-cucumber-cpp-runner/blob/main/cucumber_cpp/library/plugin/PLUGIN_ARCHITECTURE.md)
describes the loading sequence and the design in detail.
