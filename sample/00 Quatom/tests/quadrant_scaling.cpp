// Test de echte quadrant-renderlus met een geheugen-framebuffer.
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>
#include "AtomVideo.h"
static constexpr u32 Guard=0x13579BDF;
class CBcmFrameBuffer {
public:
 unsigned width,height,pitchWords;
 std::vector<u32> pixels;
 CBcmFrameBuffer(unsigned w,unsigned h):width(w),height(h),pitchWords(w+8),pixels((w+8)*h+32,Guard){}
 unsigned GetWidth(){return width;}
 unsigned GetHeight(){return height;}
 unsigned GetPitch(){return pitchWords*4;}
 u32* Buffer(){return pixels.data()+16;}
};
static u32* GetFrameBufferPtr(CBcmFrameBuffer& f){return f.Buffer();}
struct TQuadrantMetrics {
 unsigned dstW,dstH,baseX[4],baseY[4],consoleX;
 u32 stepX16,stepY16;
};
static bool g_bFullscreenMode=false;
static const u32 Palette8[1]={0xFF000000};
static u8 s_LastVRAM[4][256*192];
static bool s_InitializedVRAM[4]={};
struct FakeEmulator{void ResetVRAMChanged(){}};
class CAtomRunner {
public:
 static unsigned m_nActiveCore;
 static CAtomRunner* Get(){static CAtomRunner r;return &r;}
 FakeEmulator* GetEmulator(unsigned){static FakeEmulator e;return &e;}
};
unsigned CAtomRunner::m_nActiveCore=0;
struct Welcome {
 bool playing=false;
 bool IsPlaying(unsigned){return playing;}
 void DrawCurrentFrameCentered(u32* fb,int pitch,int,int,unsigned w,unsigned h,unsigned){
  fb[(h/2)*pitch+w/2]=0xFF123456;
 }
}g_WelcomeAnim;
// ACTUAL_QUADRANT_CODE
static void CheckGuards(CBcmFrameBuffer& f,const TQuadrantMetrics& m,unsigned core){
 for(unsigned y=0;y<f.height;++y){
  for(unsigned x=0;x<f.pitchWords;++x){
   const bool inQuad=x>=m.baseX[core] && x<m.baseX[core]+m.dstW &&
                     y>=m.baseY[core] && y<m.baseY[core]+m.dstH;
   if(!inQuad && f.Buffer()[y*f.pitchWords+x]!=Guard)
    throw std::runtime_error("renderer wrote outside quadrant or into pitch padding");
  }
 }
 for(unsigned i=0;i<16;++i)
  if(f.pixels[i]!=Guard || f.pixels[f.pixels.size()-1-i]!=Guard)
   throw std::runtime_error("framebuffer guard overwritten");
}
int main(){
 try{
  const unsigned sizes[][2]={{1344,768},{1920,1080},{1280,720},{1024,768},{640,480},{832,384}};
  unsigned cases=0;
  for(auto& size:sizes){
   for(unsigned core=0;core<4;++core){
    CBcmFrameBuffer actual(size[0],size[1]);
    auto metrics=GetQuadrantMetrics(actual);
    std::vector<u8> source(256*192);
    for(unsigned y=0;y<192;++y)
     std::fill(source.begin()+y*256,source.begin()+(y+1)*256,(y&1)?1:4);
    s_InitializedVRAM[core]=false;
    RenderCoreQuadrantDirect(actual,core,source.data(),true);
    // Afwisselend even/oneven lijnen, inclusief boven- en onderrand.
    const unsigned rows[]={0,1,17,18,190,191};
    for(unsigned row:rows){
     for(unsigned x=0;x<256;++x)source[row*256+x]=(x&1)?3:5;
     RenderCoreQuadrantDirect(actual,core,source.data(),true);
     CBcmFrameBuffer expected=actual;
     s_InitializedVRAM[core]=false;
     RenderCoreQuadrantDirect(expected,core,source.data(),true);
     if(actual.pixels!=expected.pixels){
      for(unsigned dy=0;dy<metrics.dstH;++dy){
       auto offset=(metrics.baseY[core]+dy)*actual.pitchWords+metrics.baseX[core];
       if(std::memcmp(actual.Buffer()+offset,expected.Buffer()+offset,metrics.dstW*4)){
        std::fprintf(stderr,"FAIL %ux%u core %u source row %u: stale destination row %u\n",
                     size[0],size[1],core,row,dy);
        break;
       }
      }
      return 1;
     }
     CheckGuards(actual,metrics,core);
     ++cases;
    }
    auto unchanged=actual.pixels;
    RenderCoreQuadrantDirect(actual,core,source.data(),true);
    if(actual.pixels!=unchanged)throw std::runtime_error("unchanged frame modified pixels");
    // F5 -> F1: framebuffer weg, bronbeeld identiek, overige animaties lopen door.
    CBcmFrameBuffer cleared(size[0],size[1]);
    s_InitializedVRAM[core]=false;
    g_WelcomeAnim.playing=true;
    RenderCoreQuadrantDirect(cleared,core,source.data(),false);
    CBcmFrameBuffer overlayExpected=actual;
    auto center=(metrics.baseY[core]+metrics.dstH/2)*actual.pitchWords+
                metrics.baseX[core]+metrics.dstW/2;
    overlayExpected.Buffer()[center]=0xFF123456;
    if(cleared.pixels!=overlayExpected.pixels)
     throw std::runtime_error("animation failed to restore Acorn background after fullscreen clear");
    RenderCoreQuadrantDirect(cleared,core,source.data(),false);
    if(cleared.pixels!=overlayExpected.pixels)
     throw std::runtime_error("animation changed its restored background");
    // StopCore invalideert de quadrantcache om de overlay te verwijderen.
    g_WelcomeAnim.playing=false;
    s_InitializedVRAM[core]=false;
    RenderCoreQuadrantDirect(cleared,core,source.data(),false);
    if(cleared.pixels!=actual.pixels)
     throw std::runtime_error("stopped animation left stale overlay pixels");
    CheckGuards(cleared,metrics,core);
    std::fill(source.begin(),source.end(),0);
    s_InitializedVRAM[core]=false;
    RenderCoreQuadrantDirect(cleared,core,source.data(),false);
    for(unsigned dy=0;dy<metrics.dstH;++dy)
     for(unsigned dx=0;dx<metrics.dstW;++dx)
      if(cleared.Buffer()[(metrics.baseY[core]+dy)*cleared.pitchWords+metrics.baseX[core]+dx]!=0xFF000000)
       throw std::runtime_error("quadrant background must be black, including the active core");
   }
  }
  std::printf("Quadrant scaling: %u changed-line cases passed (6 sizes, 4 cores, even/odd and edges).\n",cases);
  return 0;
 }catch(const std::exception& e){
  std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;
 }
}
