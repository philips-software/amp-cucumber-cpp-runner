# Context and fixtures

Steps and hooks are separate pieces of code. To pass data between them, every step and hook body
has a `context` member of type `cucumber_cpp::Context`. A context is a small store of values that
you address either by type or by a string key.

```cpp
GIVEN("there are {int} cucumbers", (std::int32_t count))
{
    context.InsertAt("cucumbers", count);
}

THEN("I should have {int} cucumbers", (std::int32_t expected))
{
    EXPECT_THAT(context.Get<std::int32_t>("cucumbers"), testing::Eq(expected));
}
```

`Get` throws a `KeyNotFound` exception (derived from `std::out_of_range`) when there is no such
value, so a typo in a key fails the step instead of silently returning something else.

!!! warning
    Values are looked up by key only. The type you request is not checked against the type that
    was stored, so always read a value with exactly the type it was stored with. For example, a
    value stored with `InsertAt("cucumbers", std::int32_t{ 12 })` has to be read with
    `Get<std::int32_t>("cucumbers")`, not with `Get<std::int64_t>("cucumbers")`.

## Scopes

Contexts form a hierarchy. A lookup that does not find a value in the current context continues
in the parent context. Values you store are visible in the context itself and in its children,
never in its parent.

| Context  | Lives for              | Used by                                                      |
|----------|------------------------|--------------------------------------------------------------|
| Program  | the whole test run     | `HOOK_BEFORE_ALL` and `HOOK_AFTER_ALL`                       |
| Feature  | one feature file       | `HOOK_BEFORE_FEATURE` and `HOOK_AFTER_FEATURE`               |
| Scenario | one scenario execution | scenario hooks, step hooks and steps                         |

The scenario context is created again for every attempt when a scenario is retried or repeated,
so state never leaks from one attempt into the next. Store data that has to survive in the feature
or program context instead.

Values are released in reverse insertion order when their context ends.

The program context is also available to your `main()` through
`Application::ProgramContext()`, which is a convenient way to hand command line options to your
steps:

```cpp
cucumber_cpp::Application application{};

application.CliParser().add_option("--com", *application.ProgramContext().EmplaceAt<std::string>("--com"));

return application.Run(argc, argv);
```

## Storing values

| Function                     | Stores                                                                        |
|------------------------------|-------------------------------------------------------------------------------|
| `Insert<T>(value)`           | a copy of `value`, found by type `T`                                          |
| `Emplace<T>(args...)`        | a `T` constructed in place, found by type `T`; returns a `std::shared_ptr<T>` |
| `InsertRef<T>(ref)`          | a reference to an object owned elsewhere, found by type `T`                   |
| `SetShared<T>(ptr)`          | a `std::shared_ptr<T>`, found by type `T`                                     |
| `InsertAt(key, value)`       | a copy of `value`, found by `key`                                             |
| `EmplaceAt<T>(key, args...)` | like `Emplace`, found by `key`                                                |
| `InsertRefAt(key, ref)`      | like `InsertRef`, found by `key`                                              |
| `SetShared(key, ptr)`        | like `SetShared`, found by `key`                                              |

The `...As<T, U>` variants (`InsertAs`, `EmplaceAs`, `InsertRefAs`) store a `U` so that it is
found as its base type `T`.

Keys are owned by the context. The functions accept `std::string` (copied from lvalues, moved from
rvalues), string literals and C strings. The overloads taking a `std::string_view` key still exist
for backwards compatibility but are deprecated; pass `std::string(keyView)` instead. Lookup and
removal functions keep accepting `std::string_view`.

## Reading values

| Function                              | Returns                                                 |
|---------------------------------------|---------------------------------------------------------|
| `Get<T>()`, `Get<T>(key)`             | a reference to the value; throws when it does not exist |
| `GetShared<T>()`, `GetShared<T>(key)` | the `std::shared_ptr<T>` that holds the value           |
| `Contains<T>()`, `Contains(key)`      | whether the value exists                                |
| `Clear<T>()`, `Clear(key)`            | removes the value                                       |

## Fixtures

Fixtures give you a place for logic that several steps share. They are classes derived from
`StepBase` that you pass to the `GIVEN_F`, `WHEN_F`, `THEN_F` and `STEP_F` macros. See
[Step fixtures](steps.md#step-fixtures).

A fixture is a good place to fetch a long-lived object from the context once and expose it as a
member, so steps do not repeat the lookup:

```cpp
struct CustomFixture : cucumber_cpp::StepBase
{
    using StepBase::StepBase;

    const LoadMeOnConstruction& alwaysAvailable{ context.Get<LoadMeOnConstruction>() };
};
```
