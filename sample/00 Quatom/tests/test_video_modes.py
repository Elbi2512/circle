#!/usr/bin/env python3
"""Run BASIC CLEAR through the actual ROM, then check production raster pixels."""
from pathlib import Path
import subprocess, tempfile
p=Path(__file__).resolve().parent.parent
s=(p/'atomemulator.cpp').read_text()
def function(name):
    start=s.index('void CAtomEmulator::'+name+'(')
    opening=s.index('{',start); end=opening+1; depth=1
    while depth:
        if s[end]=='{': depth+=1
        if s[end]=='}': depth-=1
        end+=1
    return s[start:end]
fixture=(p/'tests/irq_timing.cpp').read_text()
fixture=fixture[:fixture.index('int main(')]
start=fixture.index('    void RenderRasterLine(int line) {')
opening=fixture.index('{',start);end=opening+1;depth=1
while depth:
    if fixture[end]=='{':depth+=1
    if fixture[end]=='}':depth-=1
    end+=1
fixture=fixture[:start]+'''    uint8_t m_nGfxMode=0;
    uint8_t *m_pRam=ram;
    void RenderRasterLine(int);
'''+fixture[end:]
start=s.index('else if (i == 0xB800) // 6522 VIA'); opening=s.index('{',start); end=opening+1; depth=1
while depth:
    if s[end]=='{':depth+=1
    if s[end]=='}':depth-=1
    end+=1
fixture=fixture.replace('// ACTUAL_VIA_READ',s[opening+1:end-1])
start=s.index('if (addr < 0xB810)',s.index('// 9. 6522 VIA'));opening=s.index('{',start);end=opening+1;depth=1
while depth:
    if s[end]=='{':depth+=1
    if s[end]=='}':depth-=1
    end+=1
fixture=fixture.replace('// ACTUAL_VIA_WRITE',s[start:end]).replace('// ACTUAL_CORE',function('PollTime')+'\n'+function('Exec6502')+'\n'+function('RenderRasterLine'))
fixture+='''
int main(){
 // FIX kleurenrijen: zelfstandige MC6847-geometrie, onafhankelijk van de
 // productietabellen. Test alle lijnen met verschillende data per rij/byte.
 unsigned colourChecks=0;
 for(int mode:{1,5,9,13}){
  CAtomEmulator e;
  e.m_nGfxMode=mode;
  int width=mode==1?64:128;
  int height=mode==1||mode==5?64:mode==9?96:192;
  int stride=width/4;
  for(int y=0;y<height;++y)for(int b=0;b<stride;++b)
   e.ram[0x8000+y*stride+b]=(y*53+b*29) & 255;
  for(int css:{0,2}){
   e.m_nCss=css;
   for(int y=0;y<192;++y){
    e.RenderRasterLine(y);
    for(int x=0;x<256;++x){
     int sx=x*width/256,sy=y*height/192;
     int byte=e.ram[0x8000+sy*stride+sx/4];
     int expected=1+((byte>>(6-2*(sx%4)))&3)+2*css;
     if(e.m_Video.GetVRAM()[y*256+x]!=expected){
      fprintf(stderr,"FAIL colour mode %d CSS %d x %d y %d: got %u expected %d\\n",mode,css,x,y,e.m_Video.GetVRAM()[y*256+x],expected);return 5;
     }
     ++colourChecks;
    }
   }
  }
  // Herhaalde lijnen moeten hun EIGEN CSS bemonsteren, niet blind kopieren.
  for(int y=0;y<192;++y){
   e.m_nCss=(y&1)?2:0;e.RenderRasterLine(y);
   for(int x=0;x<256;++x){
    int value=e.m_Video.GetVRAM()[y*256+x];
    if((y&1)?(value<5||value>8):(value<1||value>4))return 6;
   }
  }
 }
 printf("Colour raster: %u pixel checks passed, all 192 lines and alternating CSS.\\n",colourChecks);
 for(int mode=0;mode<=4;++mode){
  CAtomEmulator e; e.piaBus=true;
  const char* names[]={"abasic.rom","afloat.rom","dosrom.rom","akernel.rom"};
  for(int i=0;i<4;++i){std::string path=std::string("SD content/roms/")+names[i];FILE* f=fopen(path.c_str(),"rb");if(!f)return 2;if(fread(e.ram+0xC000+i*4096,1,4096,f)!=4096)return 2;fclose(f);}
  e.m_pc=e.ram[0xFFFC]|(e.ram[0xFFFD]<<8);e.m_p.i=1;
  std::string input="CLEAR "+std::to_string(mode)+"\\r";unsigned index=0;bool done=false;
  for(int n=0;n<2000000;++n){
   if(e.m_pc==0xFE94){
    if(index==input.size()){done=true;break;}
    e.m_a=input[index++];e.m_pc=e.ram[0x100+(uint8_t)(e.m_s+1)]|(e.ram[0x100+(uint8_t)(e.m_s+2)]<<8);++e.m_pc;e.m_s+=2;
   }else e.Step();
  }
  printf("ROM CLEAR %d: completed=%d hardware mode=%u\\n",mode,done,e.m_Pia.GetGfxMode());
  if(!done || e.m_Pia.GetGfxMode()!=(mode?4*mode-1:0))return 3;
  if(mode){
   e.m_nGfxMode=e.m_Pia.GetGfxMode();
   // Test alle bytes en beide CSS-banken, inclusief de laatste rasterlijn.
   for(int css:{0,2})for(int byte=0;byte<256;++byte){
    memset(e.ram+0x8000,byte,6144);e.m_nCss=css;
    for(int y:{0,1,63,64,95,96,190,191}){
     e.RenderRasterLine(y);
     int width=mode==4?256:128,rows=mode==1?64:mode==2?96:192;
     for(int x=0;x<256;++x){int bit=7-((x*width/256)%8);int expected=(byte&(1<<bit))?(css?5:1):0;
      if(e.m_Video.GetVRAM()[y*256+x]!=expected){fprintf(stderr,"FAIL CLEAR %d CSS %d byte %02X x %d y %d\\n",mode,css,byte,x,y);return 4;}
     }
     (void)rows;
    }
   }
  }
 }
 puts("ROM CLEAR 1..4: actual raster pixels match two-colour decoding for every byte and both CSS banks.");
}
'''
with tempfile.TemporaryDirectory() as temp:
 b=Path(temp);(b/'circle').mkdir();(b/'circle/types.h').write_text('#pragma once\n#include <stdint.h>\nusing u8=uint8_t;using u32=uint32_t;using u64=uint64_t;\n');(b/'circle/util.h').write_text('');(b/'test.cpp').write_text(fixture)
 subprocess.run(['g++','-std=c++17','-O2','-I',str(b),'-I',str(p),str(b/'test.cpp'),str(p/'via6522.cpp'),str(p/'pia8255.cpp'),str(p/'AtomVideo.cpp'),'-o',str(b/'test')],check=True)
 subprocess.run([str(b/'test')],cwd=p,check=True)
