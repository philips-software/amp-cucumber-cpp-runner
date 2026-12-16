Feature: Steps support custom parameters
    Scenario: Parameter does not need to be default constructable
        Given a library named "steps" with source file "data/parameter.feature/not-default-constructable.cpp"
