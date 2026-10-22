// Pixelgelijkheid en incremental updates van de gemeenschappelijke F9-bitmaprenderer.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>
#include "AtomVideo.h"
static constexpr u32 Guard=0x13579BDF;
class CBcmFrameBuffer {
public:
 unsigned width,height,pitch;
 std::vector<u32> pixels;
 CBcmFrameBuffer(unsigned w,unsigned h):width(w),height(h),pitch(w+3),pixels((w+3)*h+32,Guard){}
 unsigned GetWidth(){return width;}
 unsigned GetHeight(){return height;}
 unsigned GetPitch(){return pitch*4;}
 size_t GetSize(){return pitch*height*4;}
 uintptr_t GetBuffer(){return reinterpret_cast<uintptr_t>(pixels.data()+16);}
 u32* Buffer(){return pixels.data()+16;}
 void Blank(){std::fill(pixels.begin()+16,pixels.end()-16,0);}
 void CheckGuards(){
  for(unsigned i=0;i<16;++i)
   if(pixels[i]!=Guard || pixels[pixels.size()-1-i]!=Guard)
    throw std::runtime_error("framebuffer guard overwritten");
 }
};
static u32* GetFrameBufferPtr(CBcmFrameBuffer& f){return f.Buffer();}
static bool g_bTrueFullscreen=true;
// ACTUAL_PALETTE
struct TFullscreenCache;
// ACTUAL_FULLSCREEN_STATE
static unsigned expandedLines=0;
// ACTUAL_HELPERS
// ACTUAL_RENDERERS
#include "fullscreen_reference.inc"
static unsigned comparedFrames=0;
static void Compare(CBcmFrameBuffer& actual,CBcmFrameBuffer& expected,const char* label){
 ++comparedFrames;
 if(actual.pixels!=expected.pixels){
  for(unsigned y=0;y<actual.height;++y)
   for(unsigned x=0;x<actual.width;++x)
    if(actual.Buffer()[y*actual.pitch+x]!=expected.Buffer()[y*expected.pitch+x]){
     std::fprintf(stderr,"%s %ux%u: pixel (%u,%u) %08X != %08X\\n",label,actual.width,actual.height,x,y,
                  actual.Buffer()[y*actual.pitch+x],expected.Buffer()[y*expected.pitch+x]);
     throw std::runtime_error("fullscreen pixel mismatch");
    }
  throw std::runtime_error("fullscreen pitch padding mismatch");
 }
 actual.CheckGuards();expected.CheckGuards();
}
static void TestPixels(){
 const unsigned sizes[][2]={{1366,768},{1360,768},{1920,1080},{1024,768},{1280,720},{640,480}};
 for(auto& size:sizes)for(unsigned core=0;core<4;++core)for(bool centered:{false,true}){
  g_bTrueFullscreen=centered;
  CBcmFrameBuffer actual(size[0],size[1]),expected(size[0],size[1]);
  std::vector<u8> graphics(256*192);
  for(unsigned i=0;i<graphics.size();++i)graphics[i]=(i*7+i/256)%9;
  ClearEntireHDMIFrameBuffer(actual);expected.Blank();
  auto graphicsFrame=[&](const char* label){
   RenderSingleCoreFullscreen(actual,core,graphics.data());
   ReferenceFullscreenGraphics(expected,core,graphics.data());Compare(actual,expected,label);
  };
  graphicsFrame("initial indexed bitmap");
  expandedLines=0;graphicsFrame("unchanged bitmap");
  if(expandedLines!=0)throw std::runtime_error("unchanged bitmap still expands pixel rows");
  for(unsigned row:{0u,1u,7u,190u,191u}){
   for(unsigned x=0;x<256;++x)graphics[row*256+x]=(x&1)?1:5;
   expandedLines=0;graphicsFrame("changed source line");
   if(expandedLines!=1)throw std::runtime_error("one source-line change should expand exactly one line");
  }
  std::fill(graphics.begin(),graphics.end(),4);expandedLines=0;graphicsFrame("full bitmap change");
  if(expandedLines!=192)throw std::runtime_error("full bitmap change should expand all lines");
  ClearEntireHDMIFrameBuffer(actual);expected.Blank();graphicsFrame("clear with identical bitmap");
  g_bTrueFullscreen=!centered;
  ClearEntireHDMIFrameBuffer(actual);expected.Blank();graphicsFrame("F9 layout toggle");
 }
 g_bTrueFullscreen=true;
 std::vector<u8> graphics(256*192,2);
 CBcmFrameBuffer first(1366,768),second(1366,768),expected(1366,768);
 ClearEntireHDMIFrameBuffer(first);second.Blank();expected.Blank();
 RenderSingleCoreFullscreen(first,0,graphics.data());
 RenderSingleCoreFullscreen(second,0,graphics.data());
 ReferenceFullscreenGraphics(expected,0,graphics.data());Compare(second,expected,"framebuffer pointer change");
 auto unchanged=second.pixels;
 RenderSingleCoreFullscreen(second,0,nullptr);
 if(second.pixels!=unchanged)throw std::runtime_error("null input changed framebuffer");
 CBcmFrameBuffer shared(1366,768),sharedReference(1366,768);
 std::fill(graphics.begin(),graphics.end(),0);
 ClearEntireHDMIFrameBuffer(shared);sharedReference.Blank();
 for(unsigned core:{0u,1u,0u,2u,0u,3u,0u}){
  RenderSingleCoreFullscreen(shared,core,graphics.data());
  ReferenceFullscreenGraphics(sharedReference,core,graphics.data());
  Compare(shared,sharedReference,"fullscreen core selection");
  if(shared.Buffer()[171]!=Palette8[0])
   throw std::runtime_error("palette index zero must stay black on every fullscreen core");
 }
 std::printf("Fullscreen bitmap: %u frames pixel-identical to scalar reference; all cores, palette banks, F9 layout, clipping and guards passed.\\n",comparedFrames);
}
static double Benchmark(bool reference,unsigned change){
 constexpr unsigned Frames=60;
 CBcmFrameBuffer fb(1366,768);
 std::vector<u8> graphics(256*192,1);
 g_bTrueFullscreen=true;
 ClearEntireHDMIFrameBuffer(fb);
 auto draw=[&](){
  if(reference)ReferenceFullscreenGraphics(fb,0,graphics.data());
  else RenderSingleCoreFullscreen(fb,0,graphics.data());
 };
 draw();
 auto start=std::chrono::steady_clock::now();
 for(unsigned i=0;i<Frames;++i){
  if(change==1)std::fill(graphics.begin()+(i%192)*256,graphics.begin()+(i%192+1)*256,(i&1)?3:4);
  else if(change==2)std::fill(graphics.begin(),graphics.end(),(i&1)?3:4);
  draw();
 }
 auto end=std::chrono::steady_clock::now();
 return std::chrono::duration<double,std::micro>(end-start).count()/Frames;
}
int main(int argc,char** argv){
 try{
  for(auto& cache:s_FullscreenCache)cache.graphics=new u8[256*192];
  const bool benchmarkOnly=argc>1 && std::strcmp(argv[1],"--benchmark-only")==0;
  if(!benchmarkOnly)TestPixels();
  if(argc>1 && std::strcmp(argv[1],"--verify-only")==0)return 0;
  struct Case{const char* name;unsigned change;};
  const Case cases[]={{"bitmap unchanged",0},{"bitmap one line",1},{"bitmap full change",2}};
  for(const auto& c:cases){
   double old=Benchmark(true,c.change),now=Benchmark(false,c.change);
   std::printf("HOST benchmark %-23s old %8.1f us/frame new %8.1f us/frame ratio %.2fx\\n",c.name,old,now,old/now);
  }
  return 0;
 }catch(const std::exception& e){
  std::fprintf(stderr,"FAIL: %s\\n",e.what());return 1;
 }
}
