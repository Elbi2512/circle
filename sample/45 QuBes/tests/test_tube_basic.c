#include "bbc_machine.h"
#include "bbc_second_processor.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <sched.h>
void bbc_debug_log(const char *s,unsigned a,unsigned b) {(void)s;(void)a;(void)b;}
static bbc_machine_t host;
static bbc_tube_t tube;
static bbc_second_processor_t parasite;
static unsigned char os[16384],basic[16384],dfs[16384],boot[2048];
static void load(const char *n,void *b,size_t s) {
    FILE *f=fopen(n,"rb"); assert(f); assert(fread(b,1,s,f)==s); fclose(f);
}
static char output[32768]; static unsigned outlen;
static unsigned long basic_instructions;
static void run(unsigned instructions) {
    long balance=0;
    for(unsigned i=0;i<instructions;i++) {
        if(bbc_cpu_get_pc(host.cpu)==0xffee && outlen<sizeof(output)-1) {
            unsigned char c=bbc_cpu_get_a(host.cpu);
            if(c==13 || c==10 || (c>=32 && c<127)) output[outlen++]=c;
        }
        balance += 3*bbc_machine_step(&host);
        while(balance>0) {
            uint16_t pc=vrEmu6502GetPC(parasite.cpu);
            if(pc>=0x8000 && pc<0xc000) ++basic_instructions;
            balance -= 2*bbc_second_processor_step(&parasite);
        }
    }
    output[outlen]=0;
}
/* End-to-end test: real BASIC, MOS, DFS, Tube, VIA keyboard and WD1770.
 * No OS calls are replaced; only physical keys and disk sectors are supplied. */
static FILE *disk;
static unsigned reads,writes;
static int disk_read(void *ctx,uint8_t drive,uint8_t track,uint8_t sector,
                     uint8_t side,uint8_t density,uint8_t *buf,uint16_t *len) {
    (void)ctx;(void)density;
    if(drive || side || track>=80 || sector>=10) { *len=0; return -1; }
    assert(fseek(disk,((long)track*10+sector)*256,SEEK_SET)==0);
    assert(fread(buf,1,256,disk)==256);
    *len=256; ++reads; return 0;
}
static int disk_write(void *ctx,uint8_t drive,uint8_t track,uint8_t sector,
                      uint8_t side,uint8_t density,bool deleted,const uint8_t *buf,uint16_t len) {
    (void)ctx;(void)density;(void)deleted;
    if(drive || side || track>=80 || sector>=10 || len!=256) return -1;
    assert(fseek(disk,((long)track*10+sector)*256,SEEK_SET)==0);
    assert(fwrite(buf,1,256,disk)==256); assert(fflush(disk)==0);
    ++writes; return 0;
}
static void disk_seek(void *ctx,uint8_t drive,uint8_t track) {(void)ctx;(void)drive;(void)track;}
static void create_disk(void) {
    unsigned char sector[256]={0};
    disk=fopen("tests/build/tube-basic.ssd","w+b"); assert(disk);
    for(unsigned i=0;i<800;i++) assert(fwrite(sector,1,256,disk)==256);
    memcpy(sector,"TUBETEST",8);
    rewind(disk); assert(fwrite(sector,1,256,disk)==256);
    memset(sector,0,256); sector[6]=3;sector[7]=0x20; /* 800 sectors, empty DFS */
    assert(fwrite(sector,1,256,disk)==256); assert(fflush(disk)==0);
    bbc_machine_mount_disk(&host,0,disk_read,disk_write,disk_seek,NULL);
}
/* Matrix codes are (row<<4)|column, as seen by the BBC's System VIA.
 * The runner's HID table uses the transposed coordinates. */
static void type_char(char c) {
    const char *letters="ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    const uint8_t codes[]={0x41,0x64,0x52,0x32,0x22,0x43,0x53,0x54,0x25,0x45,0x46,0x56,0x65,
                           0x55,0x36,0x37,0x10,0x33,0x51,0x23,0x35,0x63,0x21,0x42,0x44,0x61};
    uint8_t code=0xff; bool shift=false;
    const char *q=strchr(letters,c);
    if(q) code=codes[q-letters];
    else {
        switch(c) {
        case '0':code=0x27;break; case '1':code=0x30;break;case '2':code=0x31;break;
        case '3':code=0x11;break;case '4':code=0x12;break;case '5':code=0x13;break;
        case '6':code=0x34;break;case '7':code=0x24;break;case '8':code=0x15;break;
        case '9':code=0x26;break;case ' ':code=0x62;break;case '\r':code=0x49;break;
        case '"':code=0x31;shift=true;break;case '$':code=0x12;shift=true;break;
        case '%':code=0x13;shift=true;break;case '#':code=0x11;shift=true;break;
        case '(':code=0x15;shift=true;break;case ')':code=0x26;shift=true;break;
        case '=':code=0x17;shift=true;break;case '+':code=0x57;shift=true;break;
        case '*':code=0x48;shift=true;break;case ',':code=0x66;break;
        case '<':code=0x66;shift=true;break;case '>':code=0x67;shift=true;break;
        case ';':code=0x57;break;case ':':code=0x48;break;case '-':code=0x17;break;
        default:fprintf(stderr,"unsupported key %c\n",c);abort();
        }
    }
    assert(code!=0xff);
    if(shift) bbc_machine_key_event(&host,0,0,true);
    bbc_machine_key_event(&host,code>>4,code&15,true);
    run(30000); /* held across multiple 100Hz keyboard scans */
    bbc_machine_key_event(&host,code>>4,code&15,false);
    if(shift) bbc_machine_key_event(&host,0,0,false);
    run(25000); /* allow MOS to observe release before the next key */
}
static void type_line(const char *s) {
    printf("Typing: %s\n",s);
    unsigned start=outlen;
    const char *expected=s;
    while(*s) type_char(*s++);
    type_char('\r');
    run(30000);
    if(!strstr(output+start,expected)) {
        fprintf(stderr,"Keyboard echo mismatch: expected [%s], received [%s]\n",expected,output+start);
        abort();
    }
}
static bool screen_contains(const char *text) {
    const uint8_t *ram=bbc_memory_get_ram(host.mem);
    for(unsigned a=0x7c00;a+strlen(text)<=0x8000;a++)
        if(!memcmp(ram+a,text,strlen(text))) return true;
    return false;
}
static void screen_dump(void) {
    const uint8_t *ram=bbc_memory_get_ram(host.mem);
    puts("MODE 7 screen RAM:");
    for(unsigned y=0;y<25;y++) {
        for(unsigned x=0;x<40;x++) {
            uint8_t c=ram[0x7c00+y*40+x]&0x7f;
            putchar(c>=32&&c<127?c:'.');
        }
        putchar('\n');
    }
}
static void verify_disk(void) {
    uint8_t cat[512],payload[512];
    rewind(disk); assert(fread(cat,1,512,disk)==512);
    assert(cat[0x105]==8);
    assert(!memcmp(cat+8,"TUBETST",7));
    assert((cat[15]&0x7f)=='$');
    unsigned size=cat[0x10c]+256u*cat[0x10d]+((cat[0x10e]&0x30)<<12);
    unsigned start=cat[0x10f]+((cat[0x10e]&3)<<8);
    printf("DFS catalogue: $.TUBETST length=%u start=%u reads=%u writes=%u\n",size,start,reads,writes);
    assert(size==512 && start>=2 && start+2<=800);
    assert(fseek(disk,start*256,SEEK_SET)==0);assert(fread(payload,1,512,disk)==512);
    for(unsigned i=0;i<512;i++) assert(payload[i]==(uint8_t)(i*7+3));
    assert(reads>0 && writes>=4);
    puts("PASS: independently verified DFS catalogue and every saved payload byte");
}
#ifndef TUBE_BASIC_SNAPSHOT_PATH
#define TUBE_BASIC_SNAPSHOT_PATH "tests/build/tube-basic.ppm"
#endif
static void snapshot(void) {
    FILE *f=fopen(TUBE_BASIC_SNAPSHOT_PATH,"wb");assert(f);
    fprintf(f,"P6\n640 256\n255\n");
    unsigned ink=0;
    bbc_video_begin_render(&host.video);
    for(int y=0;y<256;y++) {
        uint8_t row[640];bbc_video_render_row(&host.video,y,256,row,640);
        for(int x=0;x<640;x++) {
            unsigned c=row[x]&7;uint8_t rgb[]={c&1?255:0,c&2?255:0,c&4?255:0};
            if(c) ++ink;
            assert(fwrite(rgb,1,3,f)==3);
        }
    }
    fclose(f);printf("Rendered screen: %u non-black pixels\n",ink);assert(ink>100);
}
#ifndef TUBE_BASIC_HARNESS_ONLY
int main(void) {
    setbuf(stdout,NULL);
    load("rom/os12.rom",os,sizeof(os));load("rom/basic2.rom",basic,sizeof(basic));
    load("rom/dfs1770.rom",dfs,sizeof(dfs));load("rom/tube6502.rom",boot,sizeof(boot));
    bbc_machine_init(&host,os,sizeof(os),basic,sizeof(basic));
    bbc_machine_load_sideways_rom(&host,dfs,sizeof(dfs),14);
    bbc_tube_init(&tube);assert(bbc_second_processor_init(&parasite,&tube,boot,sizeof(boot)));
    host.tube=&tube;
    bbc_memory_set_range_callbacks(host.mem,0xfee0,32,bbc_tube_host_read,bbc_tube_host_write,&tube);
    create_disk();bbc_machine_reset(&host);run(4000000);
    assert(!parasite.rom_enabled && strstr(output,"BASIC"));
    FILE *source=fopen("tests/tube_io.bas","r");assert(source);
    char line[256];
    while(fgets(line,sizeof(line),source)) {
        line[strcspn(line,"\r\n")]=0;
        if(*line) type_line(line);
    }
    fclose(source);
    outlen=0;output[0]=0;
    unsigned long before=basic_instructions;
    type_line("RUN");run(300000);
    printf("Output before INPUT:\n%s\n",output);screen_dump();
    assert(strstr(output,"TUBE SCREEN OK"));assert(strstr(output,"TYPE TOKEN"));
    assert(screen_contains("TUBE SCREEN OK"));
    type_line("HELLO42");run(5000000);
    printf("BASIC runtime output:\n%s\n",output);screen_dump();snapshot();
    assert(strstr(output,"KEYBOARD OK"));assert(strstr(output,"DISK OK"));
    assert(!strstr(output,"FAIL"));assert(screen_contains("DISK OK"));
    assert(strstr(output,"DONE"));
    assert(basic_instructions>before+1000);
    printf("Parasite instructions executed inside BASIC ROM: %lu\n",basic_instructions-before);
    verify_disk();
    puts("PASS: BASIC program on parasite: screen pixels, VIA INPUT and DFS write/read over Tube");
    fclose(disk);bbc_second_processor_destroy(&parasite);
    bbc_cpu_destroy(host.cpu);bbc_memory_destroy(host.mem);
    return 0;
}

#endif /* TUBE_BASIC_HARNESS_ONLY */
