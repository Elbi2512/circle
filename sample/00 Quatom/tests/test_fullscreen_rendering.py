#!/usr/bin/env python3
"""Compare optimized fullscreen pixels with the frozen scalar reference."""
from pathlib import Path
import subprocess
import tempfile
p=Path(__file__).resolve().parent.parent
source=(p/"atom.cpp").read_text()
def block_end(opening):
    depth=1;end=opening+1
    while depth:
        if source[end]=="{":depth+=1
        elif source[end]=="}":depth-=1
        end+=1
    return end
def function(signature):
    start=source.index(signature+"\n{")
    return source[start:block_end(source.index("{",start))]
palette_start=source.index("static const u32 Palette8[10]")
palette_end=block_end(source.index("{",palette_start))+1
state_start=source.index("struct TFullscreenCache")
state_end=source.index("static TFullscreenCache s_FullscreenCache[4];")+len("static TFullscreenCache s_FullscreenCache[4];")
helpers=function("static void ClearEntireHDMIFrameBuffer(CBcmFrameBuffer &frameBuffer)")
helpers+="\n"+function("static bool PrepareFullscreenFrame(CBcmFrameBuffer &frameBuffer, unsigned nCoreId, bool textMode)")
copy=function("static void CopyFullscreenLine(const TFullscreenCache &cache, unsigned sourceY, const u32 *line)")
helpers+="\n"+copy.replace("static void CopyFullscreenLine(","static void CopyFullscreenLineImpl(",1)
helpers+="\nstatic void CopyFullscreenLine(const TFullscreenCache& cache,unsigned y,const u32* line){++expandedLines;CopyFullscreenLineImpl(cache,y,line);}\n"
renderers=function("static void RenderSingleCoreFullscreen(CBcmFrameBuffer &frameBuffer, unsigned nCoreId, const u8 *pLocalVRAM)")
with tempfile.TemporaryDirectory(prefix="quatom-fullscreen-test-") as temp:
    build=Path(temp)
    (build/"circle").mkdir()
    (build/"circle/types.h").write_text("#pragma once\n#include <stdint.h>\nusing u8=uint8_t;using u32=uint32_t;using u64=uint64_t;\n")
    (build/"circle/util.h").write_text("#pragma once\n")
    fixture=(p/"tests/fullscreen_rendering.cpp").read_text()
    fixture=fixture.replace("// ACTUAL_PALETTE",source[palette_start:palette_end])
    fixture=fixture.replace("// ACTUAL_FULLSCREEN_STATE",source[state_start:state_end])
    fixture=fixture.replace("// ACTUAL_HELPERS",helpers).replace("// ACTUAL_RENDERERS",renderers)
    (build/"test.cpp").write_text(fixture)
    common=["g++","-std=c++17","-O2","-Wall","-Wextra","-Werror",
            "-I",str(build),"-I",str(p),"-I",str(p/"tests"),str(build/"test.cpp"),
            str(p/"AtomVideo.cpp")]
    # Sanitizers voor correctheid, daarna een aparte release-build voor timing.
    subprocess.run(common+["-fsanitize=undefined","-fno-sanitize-recover=all",
                           "-o",str(build/"verify")],check=True)
    subprocess.run([str(build/"verify"),"--verify-only"],check=True)
    subprocess.run(common+["-o",str(build/"benchmark")],check=True)
    subprocess.run([str(build/"benchmark"),"--benchmark-only"],check=True)
