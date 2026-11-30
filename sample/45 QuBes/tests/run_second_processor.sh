#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
CC=${CC:-gcc}
mkdir -p tests/build
"$CC" -std=c11 -O2 -g -I. -pthread -fsanitize=address,undefined -fno-omit-frame-pointer \
  tests/test_second_processor.c bbc_tube.c bbc_second_processor.c \
  bbc_cpu.c bbc_memory.c bbc_machine.c bbc_video.c bbc_video_ula.c \
  mc6845.c wd1770.c bbc_sysvia.c bbc_uservia.c bbc_tape.c sn76489.c \
  saa5050.c saa5050_font.c vrEmu6502.c m6522.c logger.c -lm \
  -o tests/build/test_second_processor
ASAN_OPTIONS=detect_leaks=0 ./tests/build/test_second_processor
