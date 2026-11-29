# Tester

Azayaka has an automatic tester that runs the blargg and mooneye test rom suites.

You can view the test results [here](TestResults.md)

## Description

The tester scans a directory for test roms. It runs each one until completion (or timeout) and checks pass/fail natively per suite (cartridge RAM/serial output for Blargg, CPU registers for automated Mooneye tests) or against a screenshot CRC32 for visual-only tests. It also saves a BMP screenshot for each test, alerts you if the screenshot checksum changed compared to the previous run, and generates a Markdown results table.

## Acquiring the test Roms

The Blargg test suite can be downloaded [here](https://gbdev.gg8.se/files/roms/blargg-gb-tests/), and the Mooneye test suite can be downloaded [here](https://gekkio.fi/files/mooneye-test-suite/).

A copy of all the tests are also included in the [tests directory](tests/) of this repo.

## Setup

There needs to be a folder which contains directories called "blargg" and "mooneye" which contain the respective roms.

An optional `tests.ini` file in that folder provides per-test overrides and visual-test baselines.

## Test Configuration (`tests.ini`)

`tests.ini` uses standard INI sections and `#`/`;` comments:

* `[defaults]` supports `timeout_s` (default `15`).
* `[<suite>/<rom>]` (e.g. `[mooneye/manual-only/sprite_priority.gb]`) supports:
  * `crc32` — expected hex CRC32 of the output BMP (required for visual-only tests)
  * `mode` — `dmg` or `cgb` to force hardware mode
  * `timeout_sec` — per-test timeout override in seconds
  * `skip` / `xfail` — boolean (`True`/`False`) with an optional `reason` string


