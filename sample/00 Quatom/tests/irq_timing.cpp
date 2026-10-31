// Host-regressietests: de runner voegt de echte Exec6502/PollTime-functies toe.
// Alleen RAM/I/O en Circle-randapparatuur worden vervangen door een testfixture.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <vector>
#include "via6522.h"
#include "pia8255.h"
#include "AtomVideo.h"
using u32 = uint32_t;
static constexpr int LogNotice = 0;
class CLogger {
public:
    static CLogger *Get() { static CLogger logger; return &logger; }
    void Write(const char *, int, const char *, ...) {}
};
struct BusAccess { uint16_t address; uint8_t value; bool write; };
class CAtomEmulator {
public:
    unsigned m_nCoreId=0;
    uint8_t m_a=0, m_x=0, m_y=0, m_s=0xFF;
    uint16_t m_pc=0x0200;
    struct PS { unsigned n:1, v:1, d:1, i:1, z:1, c:1; } m_p{};
    int m_cycles=0, m_tapecyc=1000000000, m_totcyc=0, m_interrupt=0;
    u64 m_audioTimeNs=0;
    bool m_bTurbo=false;
    int m_ins=0, m_lns=0, m_tapeon=0, m_nmi=0, m_oldnmi=0, m_nmilock=0;
    int m_skipint=0;
    uint8_t m_nExternalIrq=0, m_nCss=0, m_aRowCss[16]{};
    CPia8255 m_Pia;
    CVia6522 m_Via;
    CAtomVideo m_Video;
    uint8_t ram[65536]{};
    bool viaBus=false, piaBus=false, renderVideo=false;
    int rasterMode=15;
    int irqRise=-1, irqFall=-1;
    std::vector<BusAccess> bus;
    uint8_t rasterCss[16]{};
    int rasterSamples=0;
    void PollSound() {}
    // Sample CSS at the same point as the production line renderer; this
    // records palette timing without requiring Circle's physical framebuffer.
    void RenderRasterLine(int line) {
        if (line>=0 && line<16) rasterCss[line]=m_nCss;
        if (renderVideo && line>=0 && line<192)
            m_Video.RenderLine(line,ram,rasterMode,m_nCss);
        ++rasterSamples;
    }
    void PollTime(int);
    void Exec6502(int,int);
    void ApplyIrq() {
        if (m_totcyc == irqRise) m_nExternalIrq=1;
        if (m_totcyc == irqFall) m_nExternalIrq=0;
    }
    uint8_t ReadMem(uint16_t address) {
        ApplyIrq();
        // Toetsenbord-integratietest: gebruik de echte 8255, met periodieke field-sync.
        if (piaBus && (address & 0xFC00)==0xB000) {
            uint8_t value=m_Pia.Read(address);
            if ((address & 3)==2)
                value=(value & 0x7F) | ((m_totcyc/128 & 1) ? 0x80 : 0);
            return value;
        }
        uint8_t value;
        if (viaBus && (address & 0xFC00)==0xB800) {
            uint16_t addr=address;
            uint8_t val;
            // ACTUAL_VIA_READ
            value=val;
        } else {
            value=ram[address];
        }
        bus.push_back({address,value,false});
        return value;
    }
    void WriteMem(uint16_t address,uint8_t value) {
        ApplyIrq();
        bus.push_back({address,value,true});
        if (piaBus && (address & 0xFC00)==0xB000) {
            m_Pia.Write(address,value);
            m_nCss=m_Pia.GetCss(); // same PIA-to-video CSS handoff as production.
        }
        else if (viaBus && (address & 0xFC00)==0xB800) {
            uint16_t addr=address;
            uint8_t val=value;
            // ACTUAL_VIA_WRITE
        }
        else ram[address]=value;
    }
    void Program(std::initializer_list<uint8_t> code) {
        std::copy(code.begin(),code.end(),ram+m_pc);
        ram[0xFFFE]=0x00; ram[0xFFFF]=0x40;
        ram[0xFFFA]=0x00; ram[0xFFFB]=0x50;
    }
    int Step() {
        m_cycles=0; bus.clear();
        int before=m_totcyc;
        Exec6502(1,1);
        return m_totcyc-before;
    }
    void SetP(uint8_t p) {
        m_p.c=p&1; m_p.z=(p>>1)&1; m_p.i=(p>>2)&1;
        m_p.d=(p>>3)&1; m_p.v=(p>>6)&1; m_p.n=(p>>7)&1;
    }
    uint8_t GetP() const {
        return 0x20 | m_p.c | (m_p.z<<1) | (m_p.i<<2) | (m_p.d<<3) | (m_p.v<<6) | (m_p.n<<7);
    }
};
// ACTUAL_CORE
static int checks=0;
static void Check(bool condition,const char* what) {
    ++checks;
    if (!condition) throw std::runtime_error(what);
}
static uint16_t Counter(CVia6522& via,int low) {
    uint16_t value=via.Read(low); return value | (via.Read(low+1)<<8);
}
static void TestAudioTiming() {
    CAtomEmulator e;
    e.PollTime(4);
    Check(e.m_audioTimeNs==4000,"normal CPU cycles map to 1 MHz audio time");
    e.m_bTurbo=true;
    e.PollTime(5);
    Check(e.m_audioTimeNs==5000,"turbo CPU cycles map to 5 MHz audio time");
}
static void Load(CVia6522& via,int timer,uint16_t value) {
    via.Write(timer,value&255); via.Write(timer+1,value>>8);
}
static void TestVia() {
    // IFR wordt ook met IER=0 gezet; later inschakelen moet direct IRQ geven.
    for (int latch : {0,1,2,255,256,65535}) {
        CVia6522 v;
        Load(v,4,latch);
        Check(Counter(v,4)==uint16_t(latch+1),"T1 starts at latch+1 per Atomulator");
        v.UpdateTimers(latch+1);
        Check(!(v.GetIFR()&0x40),"T1 must not fire early");
        v.UpdateTimers(4);
        Check((v.GetIFR()&0x40) && !v.IsInterruptPending(),"T1 flag independent of IER at latch+5");
        v.Write(14,0xC0);
        Check(v.IsInterruptPending(),"IER enables previously set flag");
        v.Write(14,0x40);
        Check(!v.IsInterruptPending() && (v.GetIFR()&0x40),"IER disable preserves IFR");
        v.Write(14,0xC0);
        v.Read(4);
        Check(!v.IsInterruptPending() && !(v.GetIFR()&0x40),"T1CL acknowledges one-shot");
        Check(Counter(v,4)==uint16_t(latch),"T1 reloads from underflow phase");
        v.UpdateTimers(3);
        Check(v.GetT1C()==latch-3,"T1 reload phase continues after one-shot");
        v.UpdateTimers(65536);
        Check(!(v.GetIFR()&0x40),"T1 one-shot does not retrigger after wrap");

        v.Reset();
        v.Write(11,0xC0);
        v.Write(14,0xC0);
        Load(v,4,latch);
        Check((v.Read(0)&0x80)!=0,"T1 PB7 starts high in free-run");
        for (int period=0;period<4;++period) {
            v.UpdateTimers(period==0 ? latch+5 : latch+4);
            Check(v.IsInterruptPending(),"T1 free-run period is latch+2");
            Check(((v.Read(0)>>7)&1)==(period&1),"PB7 toggles on each timeout");
            Check(Counter(v,4)==uint16_t(latch),"T1 free-run reloads latch");
            Check(!v.IsInterruptPending(),"T1CL read acknowledges");
        }

        v.Reset();
        Load(v,8,latch);
        Check(Counter(v,8)==uint16_t(latch+1),"T2 starts at latch+1 per Atomulator");
        v.UpdateTimers(latch+1);
        Check(!(v.GetIFR()&0x20),"T2 must not fire early");
        v.UpdateTimers(4);
        Check(v.GetIFR()&0x20,"T2 timeout at latch+5");
        Check(Counter(v,8)==0xFFFC,"T2 underflow cycle readback");
        v.UpdateTimers(65536);
        Check(!(v.GetIFR()&0x20),"T2 one-shot must not retrigger");
    }
    CVia6522 v;
    v.Write(11,0x40); Load(v,4,2); v.UpdateTimers(3);
    v.Write(6,9); // Latch wijzigen mag de huidige teller niet herstarten.
    v.UpdateTimers(4);
    Check(v.GetIFR()&0x40,"T1 latch update keeps current timeout");
    v.Read(4); v.UpdateTimers(12);
    Check(!(v.GetIFR()&0x40),"T1 updated latch early");
    v.UpdateTimers(1);
    Check(v.GetIFR()&0x40,"T1 reload uses new latch");
    v.Reset(); v.Write(14,0xFF);
    Check(v.Read(13)==0 && v.Read(14)==0xFF,"reset clears all flags");
    v.UpdateTimers(70000);
    Check(!v.IsInterruptPending(),"reset disarms timers");
}
// IRQ STAP 1: Atomulator updateIFR() propageert een VIA-registeraccess direct.
// Deze tests gebruiken de echte VIA-read/write-branches uit atomemulator.cpp.
static void TestImmediateViaIrq() {
    {
        CAtomEmulator e; e.viaBus=true;
        e.m_Via.Write(14,0xC0); Load(e.m_Via,4,0); e.PollTime(5);
        Check(e.m_interrupt==1,"T1 asserts CPU IRQ");
        e.ReadMem(0xB804);
        Check(!e.m_Via.IsInterruptPending(),"T1CL clears VIA flag");
        Check(e.m_interrupt==0,"T1CL must clear CPU IRQ without another PollTime");
    }
    {
        CAtomEmulator e; e.viaBus=true;
        Load(e.m_Via,4,0); e.PollTime(5);
        Check(e.m_interrupt==0 && (e.m_Via.GetIFR()&0x40),"masked T1 remains pending");
        e.WriteMem(0xB80E,0xC0);
        Check(e.m_interrupt==1,"IER enable propagates pending T1 immediately");
        e.WriteMem(0xB80E,0x40);
        Check(e.m_interrupt==0 && (e.m_Via.GetIFR()&0x40),"IER disable clears only CPU line");
        e.WriteMem(0xB80E,0xC0);
        e.WriteMem(0xB80D,0x40);
        Check(e.m_interrupt==0,"IFR write acknowledges CPU IRQ immediately");
    }
    {
        CAtomEmulator e; e.viaBus=true; e.m_nExternalIrq=1;
        e.m_Via.Write(14,0xC0); Load(e.m_Via,4,0); e.PollTime(5);
        e.ReadMem(0xB804);
        Check(e.m_interrupt==1,"VIA acknowledge must preserve external GPIO IRQ");
        e.WriteMem(0xB80E,0x40);
        Check(e.m_interrupt==1,"IER disable must preserve external GPIO IRQ");
    }
    {
        CAtomEmulator e; e.viaBus=true;
        e.Program({0xEE,0x0D,0xB8}); // INC IFR: laatste write acknowledge na PollTime(1).
        e.m_Via.Write(11,0x40); e.m_Via.Write(14,0xC0); Load(e.m_Via,4,0);
        // The 6502 completes INC's final bus write before its instruction
        // cycles are charged. A T1 expiry during that charge must still IRQ.
        Check(e.Step()==13,"timer expiry after RMW bus write reaches IRQ boundary");
        Check(e.m_pc==0x4000 && e.m_Via.IsInterruptPending(),
              "RMW boundary accepts the newly expired T1");
    }
    {
        CAtomEmulator e; e.viaBus=true;
        e.Program({0xEE,0x0E,0xB8}); // INC IER: $BF -> $C0 schakelt T1 in.
        Load(e.m_Via,4,0); e.PollTime(5);
        e.m_Via.Write(14,0xBF);
        Check(e.Step()==13 && e.m_pc==0x4000,"final IER write enables IRQ at current boundary");
        Check(e.ram[0x1FF]==2 && e.ram[0x1FE]==3,"IRQ stores next instruction address");
        Check((e.ram[0x1FD]&0x30)==0x20,"hardware IRQ pushes B=0");
    }
}
// End-to-end diagnostic program: the real 6502 core runs CLI/NOPs, accepts
// a real VIA T1 IRQ, and its IRQ handler switches PIA CSS. RenderRasterLine
// samples the value before each line's CPU work, exactly like production.
static void TestCpuViaRasterCssMode(int mode) {
    CAtomEmulator e; e.viaBus=true; e.piaBus=true; e.renderVideo=true; e.rasterMode=mode;
    // Mode 0 inverted blank glyph makes foreground pixels on both sampled lines.
    if (mode==0) e.ram[0x8000]=0x80;
    else { e.ram[0x8000]=0xFF; e.ram[0x80C0]=0xFF; } // Mode 15 source rows 0 and 6.
    // CPU code configures/enables T1 through real memory-mapped VIA writes.
    e.Program({0x78,0xA9,0xC0,0x8D,0x0E,0xB8,0xA9,0x00,
               0x8D,0x04,0xB8,0x8D,0x05,0xB8,0x58,
               0xEA,0xEA,0xEA,0xEA,0xEA,0xEA});
    const uint8_t handler[]={0xA9,0x08,0x8D,0x02,0xB0,
                             0xAD,0x04,0xB8,0x40}; // CSS=1; acknowledge T1; RTI
    std::copy(std::begin(handler),std::end(handler),e.ram+0x4000);
    e.m_p.i=1;
    e.Exec6502(8,6); // CPU program, timer IRQ, and handler over eight raster lines.
    Check(e.rasterSamples==8,"eight scanline samples were captured");
    for (int line=0;line<6;++line)
        Check(e.rasterCss[line]==0,"old CSS is sampled before IRQ handler writes PIA");
    Check(e.rasterCss[6]==2 && e.rasterCss[7]==2,
          "new CSS reaches the scanline sample after the CPU-programmed T1 IRQ");
    Check(e.m_Video.GetVRAM()[0]==1,"foreground is green before palette switch");
    Check(e.m_Video.GetVRAM()[6*256]==(mode==0 ? 8 : 5),
          "foreground uses the new CSS on a scanline within the same character row");
    Check(e.m_totcyc==49,"CPU, VIA T1 and IRQ handler timing matches eight line budgets");
    Check(!(e.m_Via.GetIFR()&0x40) && e.m_interrupt==0,
          "IRQ handler acknowledges T1 through the actual memory bus");
}
static void TestCpuViaRasterCss() {
    TestCpuViaRasterCssMode(15);
    TestCpuViaRasterCssMode(0);
    std::puts("CPU/VIA/raster CSS: T1 IRQ switches CSS in graphics and text mode.");
}

// FIX/regressiedekking: voer de volledige ROM-toetsconversie uit na ROM-reset.
// De bestaande CPU-tests vervingen de 8255 door een stub en testten dit pad niet.
static void TestKeyboardRom(const char* directory) {
    for (const char* key="ASDFABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"; *key; ++key) {
        CAtomEmulator e;
        const char* names[]={"abasic.rom","afloat.rom","dosrom.rom","akernel.rom"};
        for (int i=0;i<4;++i) {
            std::string path=std::string(directory)+"/"+names[i];
            FILE* rom=std::fopen(path.c_str(),"rb");
            Check(rom!=nullptr,"keyboard ROM opens");
            Check(std::fread(e.ram+0xC000+4096*i,1,4096,rom)==4096,"keyboard ROM size");
            std::fclose(rom);
        }
        e.piaBus=true;
        e.m_pc=e.ram[0xFFFC] | (e.ram[0xFFFD]<<8);
        e.m_p.i=1;
        // Doorloop ook de echte resetcode die onder meer het toetsmasker E7 initialiseert.
        for (int n=0;n<100000;++n) e.Step();
        Check(e.ram[0xE7]==0,"ROM reset initializes keyboard mask");
        e.m_pc=0xFE94; // ROM RDCH-entry: debounce, matrixscan en ASCII-conversie.
        e.m_s=0xFD;
        e.ram[0x1FE]=0xFF; e.ram[0x1FF]=0x01; // RTS naar testsentinel $0200.
        e.m_Pia.SetShift(false);
        e.m_Pia.SetRept(true); // Sla de wachtlus op het loslaten van de vorige toets over.
        e.m_Pia.KeyDown(*key);
        int instructions=0;
        while (e.m_pc!=0x200 && ++instructions<10000) e.Step();
        Check(e.m_pc==0x200,"ROM keyboard routine returns");
        if (e.m_a!=*key)
            std::fprintf(stderr,"keyboard %c became %02X (mask E7=%02X)\\n",*key,e.m_a,e.ram[0xE7]);
        Check(e.m_a==*key,"ROM keyboard ASCII matches pressed key");
        e.m_Pia.KeyUp(*key);
        for (int row=0;row<10;++row) {
            e.m_Pia.Write(0,row);
            Check((e.m_Pia.Read(1)&0x3F)==0x3F,"key release clears matrix");
        }
    }
    std::puts("ROM keyboard: ASDF, A-Z, 0-9 and key release passed.");
}
int main(int argc,char** argv) {
    try {
        TestAudioTiming();
        TestVia();
        TestImmediateViaIrq();
        TestCpuViaRasterCss();
        std::printf("VIA timer/IRQ regressions: %d checks passed.\n",checks);
        for (int i=1;i<argc;++i) {
            if (std::string(argv[i])=="--keyboard-rom" && i+1<argc)
                TestKeyboardRom(argv[++i]);
            else
                throw std::runtime_error("unknown test argument");
        }
        return 0;
    } catch(const std::exception& e) {
        std::fprintf(stderr,"FAIL: %s\n",e.what()); return 1;
    }
}
