#!/usr/bin/env python3
"""Run the actual MMC CWD/path handlers against a host directory API fixture."""
from pathlib import Path
import subprocess
import tempfile
project=Path(__file__).resolve().parent.parent
source=(project/'AtomMC.cpp').read_text()
start=source.index('void CAtomMC::WfnSetCWDirectory()\n{')
end=source.index('\nvoid CAtomMC::WfnDirectoryRead()',start)
handler=source[start:end]
start=source.index('CString CAtomMC::GetFullPath(')
end=source.index('\nint CAtomMC::WildCmp(',start)
path_handler=source[start:end]
fixture=r"""
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdarg>
#include <set>
#include <string>
#include <stdexcept>
constexpr int MAXPATH=260, STATUS_OK=0x3F, STATUS_COMPLETE=0x40;
constexpr int FR_OK=0, FR_NO_PATH=5, FR_INVALID_NAME=6;
using FRESULT=int;
struct DIR {};
struct CString {
 std::string s;
 void Format(const char* format,...) {
  char buffer[2048]; va_list args; va_start(args,format);
  std::vsnprintf(buffer,sizeof(buffer),format,args); va_end(args); s=buffer;
 }
 operator const char*() const { return s.c_str(); }
 CString& operator+=(const char* suffix) {s+=suffix;return *this;}
};
const char* const s_CoreFolderNames[]={"SD:/Gera/","SD:/Rola/","SD:/Kevo/","SD:/Towa/"};
static std::set<std::string> directories;
static std::string attempted;
static int opens=0, closes=0;
int f_opendir(DIR*,const char* path) {++opens;attempted=path;return directories.count(path)?FR_OK:FR_NO_PATH;}
void f_closedir(DIR*) {++closes;}
struct Emulator {unsigned core=0;unsigned GetCoreID(){return core;}};
class CAtomMC {
public:
 Emulator emulator;
 Emulator* m_pEmulator=&emulator;
 char m_currentPath[MAXPATH+1]{};
 uint8_t m_globalData[256]{};
 uint8_t m_mmcToAtom=0;
 void WfnSetCWDirectory();
 CString GetFullPath(const char*);
 void Command(const std::string& path){
  if(path.size()>=sizeof(m_globalData))throw std::runtime_error("invalid fixture input");
  std::memset(m_globalData,0,sizeof(m_globalData));
  std::memcpy(m_globalData,path.c_str(),path.size());WfnSetCWDirectory();
 }
};
// ACTUAL_HANDLERS
static int checks=0;
static void Check(bool result,const char* label){++checks;if(!result)throw std::runtime_error(label);}
int main(){try{
 for(unsigned core=0;core<4;++core){
  std::string root=s_CoreFolderNames[core];
  for(const char* path:{"","map","map/map","other"})directories.insert(root+path);
  CAtomMC mc;mc.emulator.core=core;
  auto cwd=[&](const std::string& input,const char* expected){
   mc.Command(input);Check(mc.m_mmcToAtom==STATUS_OK,"existing CWD failed");
   Check(mc.m_currentPath==std::string(expected),"incorrect current directory");
   Check(attempted==root+expected,"incorrect core-root path");
  };
  cwd("/","");cwd("/map","map");cwd("/map/map","map/map");
  Check(mc.GetFullPath("FILE").s==root+"map/map/FILE","nested file path incorrect");
  Check(mc.GetFullPath("/FILE").s==root+"FILE","absolute file path incorrect");
  cwd("/map/map","map/map");cwd("..","map");cwd("map","map/map");
  cwd("/other","other");cwd("/map//map/","map/map");
  cwd(".././map","map/map");cwd("../../..","");cwd("..","");cwd("","");
  cwd("/map/map","map/map");
  mc.Command("/missing/child");Check(mc.m_mmcToAtom==(STATUS_COMPLETE|FR_NO_PATH),"missing path status");
  Check(mc.m_currentPath==std::string("map/map"),"failed CWD changed current directory");
  cwd("..","map");
  std::string longName(200,'a');directories.insert(root+longName);cwd("/"+longName,longName.c_str());
  const int before=opens;mc.Command(std::string(100,'b'));
  Check(mc.m_mmcToAtom==(STATUS_COMPLETE|FR_INVALID_NAME),"oversized path not rejected");
  Check(mc.m_currentPath==longName,"oversized path changed current directory");
  Check(opens==before,"oversized path reached filesystem");
  std::memset(mc.m_globalData,'x',sizeof(mc.m_globalData));mc.WfnSetCWDirectory();
  Check(mc.m_mmcToAtom==(STATUS_COMPLETE|FR_INVALID_NAME),"unterminated input not rejected");
  Check(mc.m_currentPath==longName,"unterminated input changed current directory");
 }
 Check(closes>0 && closes<=opens,"directory handle accounting");
 std::printf("MMC CWD: %d checks passed; absolute/relative nested paths, root, parent, failures and bounds on all cores.\n",checks);
 return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
"""
fixture=fixture.replace('// ACTUAL_HANDLERS',handler+'\n'+path_handler)
with tempfile.TemporaryDirectory(prefix='quatom-cwd-test-') as tmp:
    build=Path(tmp)
    (build/'test.cpp').write_text(fixture)
    binary=build/'test'
    subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all',str(build/'test.cpp'),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
