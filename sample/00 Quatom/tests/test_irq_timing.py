#!/usr/bin/env python3
"""Build/run the actual CPU/VIA on a host with g++, without Circle hardware.
Usage: python3 tests/test_irq_timing.py
The fixture only replaces memory/devices. Exec6502, PollTime and via6522.cpp
are compiled directly from the project sources, so tests exercise production code.
"""
from pathlib import Path
import subprocess
import tempfile

project = Path(__file__).resolve().parent.parent
source = (project / "atomemulator.cpp").read_text()
def block_at(start):
    opening = source.index("{", start)
    depth = 1
    end = opening + 1
    while depth:
        if source[end] == "{": depth += 1
        elif source[end] == "}": depth -= 1
        end += 1
    return opening, end

def function(name):
    start = source.index("void CAtomEmulator::" + name + "(")
    _, end = block_at(start)
    return source[start:end]

# Extract only the VIA branch from the real memory decoder. The rest of the
# host memory bus remains a fixture; IRQ propagation itself is production code.
read_start = source.index("else if (i == 0xB800) // 6522 VIA")
read_open, read_end = block_at(read_start)
via_read = source[read_open+1:read_end-1]
write_start = source.index("// 9. 6522 VIA")
write_start = source.index("if (addr < 0xB810)", write_start)
_, write_end = block_at(write_start)
via_write = source[write_start:write_end]

with tempfile.TemporaryDirectory(prefix="quatom-irq-tests-") as temp:
    build = Path(temp)
    (build / "circle").mkdir()
    (build / "circle/types.h").write_text("#pragma once\n#include <stdint.h>\nusing u8=uint8_t; using u32=uint32_t; using u64=uint64_t;\n")
    (build / "circle/util.h").write_text("#pragma once\n")
    fixture = (project / "tests/irq_timing.cpp").read_text()
    fixture = fixture.replace("// ACTUAL_VIA_READ", via_read)
    fixture = fixture.replace("// ACTUAL_VIA_WRITE", via_write)
    actual = function("PollTime") + "\n\n" + function("Exec6502")
    (build / "test.cpp").write_text(fixture.replace("// ACTUAL_CORE", actual))
    binary = build / "test"
    subprocess.run(["g++", "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror",
                    "-fsanitize=undefined", "-fno-sanitize-recover=all",
                    "-I", str(project), "-I", str(build), str(build / "test.cpp"),
                    str(project / "via6522.cpp"), str(project / "pia8255.cpp"), str(project / "AtomVideo.cpp"), "-o", str(binary)], check=True)
    subprocess.run([str(binary), "--keyboard-rom", str(project / "SD content/roms")], check=True)
