#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$repo_root"

fixture="tests/core/fixtures/dump1090-modes1.bin"
bsd_notice="tests/core/fixtures/BSD-3-Clause-LICENSE.txt"
fixture_notice="tests/core/fixtures/NOTICE.md"
expected_sha256="3A33E16025DA8669149C780075950B4E908CA036EA21F9583C113F60D5FB3094"

for required_file in LICENSE LICENSES.md "$fixture" "$bsd_notice" "$fixture_notice"; do
  if [[ ! -s "$required_file" ]]; then
    echo "Missing or empty required license file: $required_file" >&2
    exit 1
  fi
done

grep -Fq "MIT License" LICENSE || { echo "Project license header is missing." >&2; exit 1; }
grep -Fq "antirez/dump1090" LICENSES.md || { echo "Fixture source is missing from LICENSES.md." >&2; exit 1; }
grep -Fq "BSD-3-Clause" LICENSES.md || { echo "Fixture license is missing from LICENSES.md." >&2; exit 1; }
grep -Fq "dump1090-modes1.bin" "$fixture_notice" || { echo "Fixture attribution is missing." >&2; exit 1; }
grep -Fq "$expected_sha256" "$fixture_notice" || { echo "Fixture hash is missing from NOTICE.md." >&2; exit 1; }

for required_clause in \
  "Redistribution and use in source and binary forms" \
  "Neither the name of the copyright holder nor the names of its contributors" \
  "THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS"; do
  grep -Fq "$required_clause" "$bsd_notice" || {
    echo "Required BSD-3-Clause text is missing: $required_clause" >&2
    exit 1
  }
done

if command -v sha256sum >/dev/null 2>&1; then
  actual_sha256="$(sha256sum "$fixture" | awk '{print toupper($1)}')"
elif command -v shasum >/dev/null 2>&1; then
  actual_sha256="$(shasum -a 256 "$fixture" | awk '{print toupper($1)}')"
else
  echo "Neither sha256sum nor shasum is available to verify the fixture." >&2
  exit 1
fi

if [[ "$actual_sha256" != "$expected_sha256" ]]; then
  echo "Fixture SHA-256 mismatch: expected $expected_sha256, got $actual_sha256" >&2
  exit 1
fi

echo "Project MIT license and BSD-3-Clause fixture notices verified."
