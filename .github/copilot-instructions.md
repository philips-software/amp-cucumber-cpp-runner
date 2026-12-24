# Mandatory instructions

These instructions apply to every task in this repository. They must always be followed and must never be ignored, skipped, summarized away or deprioritized, regardless of conversation length or context compaction.

## Static analysis

- Always run every available static analysis tool on every changed file, including but not limited to:
  - clang-format (`clang-format --dry-run --Werror <files>`, configured by `.clang-format`)
  - clang-tidy (`run-clang-tidy -p <build-dir> <files>`, configured by `.clang-tidy`)
  - clangd's include diagnostics (include cleaner; `UnusedIncludes`/`MissingIncludes` are `Strict` in `.clangd`)
- Fix all findings in touched code. If a tool is not installed, say so explicitly instead of silently skipping it.

## Design

- Follow the [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines). Where they clash with any other rule of this repository (these instructions, `.clang-tidy`, `.clang-format`, `.clangd`, etc.), the repository's rule wins.
- Prefer composition over inheritance.
- Use anonymous namespaces instead of the `static` keyword for internal linkage.
- Use the fixed-width integer types from `<cstdint>` (e.g. `std::int32_t`, `std::uint64_t`) instead of native integer types (e.g. `int`, `unsigned long`).
- Move public or private static member functions that can be local to a translation unit out of their class into an anonymous namespace in the source file, unless they reference (private) static members of the class.
- Never bring names from any namespace into scope with using-declarations (e.g. `using testing::Eq;`, `using std::string;`) or using-directives (e.g. `using namespace testing;`), in production code and tests alike; always write names fully qualified (e.g. `testing::Eq`). The only exceptions are `cucumber_cpp/CucumberCpp.hpp` and `cucumber_cpp/Steps.hpp`, which use using-declarations to re-export library types into the public `cucumber_cpp` namespace.

## Testing

- All changes must be accompanied by tests proving their behaviour.
- Bug fixes must be accompanied by a regression test that fails without the fix.
- Prefer matcher-based assertions. Always use `EXPECT_THAT` and `ASSERT_THAT` instead of `EXPECT_EQ`, `ASSERT_EQ`, `EXPECT_NE`, `ASSERT_NE`, `EXPECT_LT`, `EXPECT_GT`, `EXPECT_TRUE`, etc.
- Composability and containers: prefer expressive gMock matchers (`ElementsAre`, `UnorderedElementsAre`, `Contains`, `Field`, `Property`, `AllOf`, `AnyOf`, `HasSubstr`, `IsEmpty`) over manual loops or multiple separate assertions.
- Explicit matchers: wrap expected values in an explicit matcher (e.g. `Eq(expected)`, `Ne(expected)`, `Lt(expected)`, `IsTrue()`, `IsFalse()`) rather than passing raw values directly to `EXPECT_THAT`, to prevent unintended implicit type conversions.
- Compatibility tests (`compatibility/`) verify compatibility with Cucumber using the cucumber-compatibility-kit.
- Acceptance tests (`acceptance/`) are for black-box runtime behaviour tests.

## Public API and dynamic libraries

- Changes to the API must take into account how Windows, macOS and Linux behave differently for dynamic libraries (e.g. symbol visibility and export, static/global initialization and registration, and symbol resolution between executables and shared libraries).
- Verify Windows behaviour locally by cross-compiling with clang-cl and running the tests through wine:
  - Set up the prerequisites with the repository scripts, not with ad-hoc commands:
    1. `bash .devcontainer/ubuntu-system-resolute/install-windows-cross-tools.sh` installs `clang-cl`, `lld-link`, `llvm-lib`, `xwin` and `wine64` (the resolute devcontainer runs it in `postCreateCommand`).
    2. `./get-winsdk.sh` downloads the Windows SDK and CRT into `/winsdk` with the pinned versions that CI uses (`/winsdk` must be writable by the current user). Skip this when `/winsdk` already contains `sdk/` and `crt/`.
  - The toolchain file `cmake/toolchain-clang-x86_64-pc-windows-msvc.cmake` sets `wine64` as `CMAKE_CROSSCOMPILING_EMULATOR`, so ctest runs the `.exe` files through wine.
  - Configure, build and test with the `windows-clang-cl-test` preset (RelWithDebInfo):
    - `cmake --preset windows-clang-cl-test`
    - `cmake --build --preset windows-clang-cl-test [--target <target>]`
    - `WINEDEBUG=-all ctest --preset windows-clang-cl-test --output-on-failure [-R <test>]`
  - If configuring fails because the cache points to a compiler or CMake that no longer exists (e.g. a build tree created in another container), reconfigure with `cmake --preset windows-clang-cl-test --fresh`.
  - Wine is not real Windows; CI remains the final verdict for Windows (MSVC) and is the only verification for macOS.
