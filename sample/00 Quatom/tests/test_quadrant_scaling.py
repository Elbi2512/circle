#!/usr/bin/env python3
"""Exercise the actual quadrant scaler/cache with changed source scanlines."""
from pathlib import Path
import subprocess
import tempfile
p=Path(__file__).resolve().parent.parent
source=(p/"atom.cpp").read_text()
def function(signature):
    start=source.index(signature+"\n{")
    opening=source.index("{",start)
    depth=1
    end=opening+1
    while depth:
        if source[end]=="{":depth+=1
        elif source[end]=="}":depth-=1
        end+=1
    return source[start:end]
actual=function("static TQuadrantMetrics GetQuadrantMetrics(CBcmFrameBuffer &frameBuffer)")
actual+="\n"+function("static void RenderCoreQuadrantDirect(CBcmFrameBuffer &frameBuffer, unsigned nCoreId, const u8 *pLocalVRAM, bool bIgnoreAnim)")
with tempfile.TemporaryDirectory(prefix="quatom-quadrant-test-") as temp:
    build=Path(temp)
    (build/"circle").mkdir()
    (build/"circle/types.h").write_text("#pragma once\n#include <stdint.h>\nusing u8=uint8_t;using u32=uint32_t;using u64=uint64_t;\n")
    (build/"circle/util.h").write_text("#pragma once\n")
    fixture=(p/"tests/quadrant_scaling.cpp").read_text()
    (build/"test.cpp").write_text(fixture.replace("// ACTUAL_QUADRANT_CODE",actual))
    subprocess.run(["g++","-std=c++17","-O2","-Wall","-Wextra","-Werror",
                    "-fsanitize=undefined","-fno-sanitize-recover=all",
                    "-I",str(build),"-I",str(p),str(build/"test.cpp"),
                    str(p/"AtomVideo.cpp"),"-o",str(build/"test")],check=True)
    subprocess.run([str(build/"test")],check=True)
