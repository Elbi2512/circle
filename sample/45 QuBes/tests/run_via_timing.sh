#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p tests/build
"${CC:-gcc}" -std=c11 -O2 -I. -fsanitize=address,undefined \
  tests/test_via_timing.c m6522.c logger.c -o tests/build/test_via_timing
./tests/build/test_via_timing
