# Parameter types

## Built-in parameter types

The argument list of a step has to match the parameter types used in its Cucumber expression:

| Cucumber expression | Parsed as      | Notes                              |
|---------------------|----------------|------------------------------------|
| `{int}`             | `std::int32_t` |                                    |
| `{float}`           | `float`        |                                    |
| `{word}`            | `std::string`  | words without whitespace           |
| `{string}`          | `std::string`  | "banana split" or 'banana split'   |
| `{}`                | `std::string`  |                                    |
| `{bigdecimal}`      | `double`       | non-standard                       |
| `{biginteger}`      | `std::int64_t` | non-standard                       |
| `{byte}`            | `std::int8_t`  |                                    |
| `{short}`           | `std::int16_t` |                                    |
| `{long}`            | `std::int64_t` |                                    |
| `{double}`          | `double`       |                                    |

amp-cucumber-cpp-runner has full support for Cucumber expressions. See the [Cucumber Expressions
documentation](https://github.com/cucumber/cucumber-expressions#readme) for the details.

## Custom parameter types

Use `PARAMETER` to define your own parameter type. The body converts the captured text into the
value your step receives:

```cpp
struct Flight
{
    std::string from;
    std::string to;
};

PARAMETER(Flight, ("flight", "([A-Z]{3})-([A-Z]{3})", true), (const std::string& from, const std::string& to))
{
    return Flight{ from, to };
}

STEP("{flight} has been delayed", (const Flight& flight))
{
    EXPECT_THAT(flight.from, testing::StrEq("LHR"));
    EXPECT_THAT(flight.to, testing::StrEq("CDG"));
}
```

The macro has this form:

```text
PARAMETER(<return type>, (<name>, <regular expression>, <use for snippets>), (<capture1, capture2, ...>))
```

!!! note
    `<use for snippets>` is not supported yet.

The number of arguments has to match the number of top-level capture groups in the regular
expression. A capture group can be optional; use `std::optional<std::string>` for such an argument:

```cpp
PARAMETER(int, ("optint", "([0-9]+)?", false), (const std::optional<std::string>& opt))
{
    if (!opt)
    {
        return 0;
    }

    return std::stoi(*opt);
}
```

## Parameter maps

Many custom parameters simply map a fixed set of words to values, for example enum values.
`PARAMETER_MAP` builds such a parameter from an inline list of key/value pairs:

```cpp
enum class State
{
    connected,
    disconnected,
    standby,
};

PARAMETER_MAP(State, ("state", true), ({ "connected", State::connected }, { "disconnected", State::disconnected }, { "standby", State::standby }));

STEP("the device is {state}", (State state))
{
    EXPECT_THAT(state, testing::Eq(State::connected));
}
```

The macro has this form:

```text
PARAMETER_MAP(<value type>, (<name>, <use for snippets>), ({<key1>, <value1>}, {<key2>, <value2>}, ...))
```

- The keys are turned into a single capture group, for example `(disconnected|connected|standby)`.
- Keys are matched literally and case-sensitively. Regular expression characters in keys are
  escaped.
- Longer keys are tried first, so a key that is a prefix of another key (for example `on` and
  `one`) is resolved correctly.
- An empty list, an empty key or a duplicate key is rejected with a `std::invalid_argument`
  exception when the parameter is registered.
