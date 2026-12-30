@bindings
Feature: Run-scoped binding state
    Scenario Outline: Member functions and lambdas share a fixture
        Given the binding counter increases by <add>
        Then the binding counter is <result>

        @start:10
        Examples:
            | add | result |
            | 3   | 13     |
            | 20  | 30     |

        @start:20
        Examples:
            | add | result |
            | 3   | 23     |
            | 21  | 42     |
