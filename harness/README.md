# Test harness

Tests live alongside the code they exercise:

- Library component tests: `NN-name/tests/ID.cpp` (`TEST_CASE`, `REQUIRE`, `REQUIRE_EQ`).
- SOLVE golden cases: `NN-name/tests/ID.json`.
- TOOL golden cases: `NN-name/tests/ID.json`.

Each JSON case has a descriptive `name`, an `input` string, and an `expected` output string. Output is compared byte-for-byte. Run one problem with `./dsa check ID`; empty case lists report as `EMPTY`.
