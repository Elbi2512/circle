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
static void unit_tests(void) {
    bbc_tube_init(&tube);
    assert((bbc_tube_host_read(0,&tube)&0xc0)==0x40);
    for(unsigned r=0;r<4;r++) {
        unsigned a=2*r+1;
        if(r==2) (void)bbc_tube_host_read(a,&tube);
        bbc_tube_host_write(a,0x51+r,&tube);
        bbc_tube_lock(&tube);
        assert(bbc_tube_parasite_read(&tube,a)==0x51+r);
        bbc_tube_parasite_write(&tube,a,0x61+r);
        bbc_tube_unlock(&tube);
        assert(bbc_tube_host_read(a,&tube)==0x61+r);
    }
    for(unsigned i=0;i<24;i++) {
        bbc_tube_lock(&tube); bbc_tube_parasite_write(&tube,1,i); bbc_tube_unlock(&tube);
    }
    bbc_tube_lock(&tube);
    assert(!(bbc_tube_parasite_read(&tube,0)&0x40));
    bbc_tube_unlock(&tube);
    for(unsigned i=0;i<24;i++) assert(bbc_tube_host_read(1,&tube)==i);
    bbc_tube_host_write(0,0x90,&tube); /* two-byte R3 */
    bbc_tube_host_write(5,0x12,&tube);
    bbc_tube_lock(&tube); assert(!(bbc_tube_parasite_read(&tube,4)&0x80)); bbc_tube_unlock(&tube);
    bbc_tube_host_write(5,0x34,&tube);
    bbc_tube_lock(&tube);
    assert(bbc_tube_parasite_read(&tube,4)&0x80);
    assert(bbc_tube_parasite_read(&tube,5)==0x12);
    assert(bbc_tube_parasite_read(&tube,5)==0x34);
    bbc_tube_unlock(&tube);
    bbc_tube_host_write(0,0x8f,&tube);
    bbc_tube_host_write(1,1,&tube);
    bbc_tube_lock(&tube);
    assert(bbc_tube_parasite_irq(&tube));
    bbc_tube_parasite_write(&tube,7,2);
    bbc_tube_unlock(&tube);
    assert(bbc_tube_host_irq(&tube));
    (void)bbc_tube_host_read(7,&tube);
    assert(!bbc_tube_host_irq(&tube));
    bbc_tube_reset(&tube);
    puts("PASS: four channels, FIFO order/full, R3 two-byte handshake, IRQ and reset");
}

static void *echo_thread(void *unused) {
    (void)unused;
    for(unsigned i=0;i<100000;i++) {
        bool available=false;
        uint8_t v=0;
        while(!available) {
            bbc_tube_lock(&tube);
            if(bbc_tube_parasite_read(&tube,0)&0x80) {
                v=bbc_tube_parasite_read(&tube,1); available=true;
            }
            bbc_tube_unlock(&tube);
            if(!available) sched_yield();
        }
        bool room=false;
        while(!room) {
            bbc_tube_lock(&tube);
            if(bbc_tube_parasite_read(&tube,0)&0x40) {
                bbc_tube_parasite_write(&tube,1,v); room=true;
            }
            bbc_tube_unlock(&tube);
            if(!room) sched_yield();
        }
    }
    return NULL;
}
static void concurrent_test(void) {
    pthread_t thread;
    bbc_tube_init(&tube);
    assert(pthread_create(&thread,NULL,echo_thread,NULL)==0);
    for(unsigned i=0;i<100000;i++) {
        while(!(bbc_tube_host_read(0,&tube)&0x40)) sched_yield();
        bbc_tube_host_write(1,(uint8_t)i,&tube);
        while(!(bbc_tube_host_read(0,&tube)&0x80)) sched_yield();
        assert(bbc_tube_host_read(1,&tube)==(uint8_t)i);
    }
    assert(pthread_join(thread,NULL)==0);
    puts("PASS: 100000 ordered round trips between simultaneous host/parasite threads");
}

static char output[32768]; static unsigned outlen;
static void run(unsigned instructions) {
    long balance=0;
    for(unsigned i=0;i<instructions;i++) {
        if(bbc_cpu_get_pc(host.cpu)==0xffee && outlen<sizeof(output)-1) {
            unsigned char c=bbc_cpu_get_a(host.cpu);
            if(c==13 || c==10 || (c>=32 && c<127)) output[outlen++]=c;
        }
        balance += 3*bbc_machine_step(&host);
        while(balance>0) balance -= 2*bbc_second_processor_step(&parasite);
    }
    output[outlen]=0;
}
int main(void) {
    setbuf(stdout,NULL);
    unit_tests();
    concurrent_test();
    load("rom/os12.rom",os,sizeof(os)); load("rom/basic2.rom",basic,sizeof(basic));
    load("rom/dfs1770.rom",dfs,sizeof(dfs)); load("rom/tube6502.rom",boot,sizeof(boot));
    bbc_machine_init(&host,os,sizeof(os),basic,sizeof(basic));
    bbc_machine_load_sideways_rom(&host,dfs,sizeof(dfs),14);
    bbc_tube_init(&tube);
    assert(bbc_second_processor_init(&parasite,&tube,boot,sizeof(boot)));
    host.tube=&tube;
    bbc_memory_set_range_callbacks(host.mem,0xfee0,32,bbc_tube_host_read,bbc_tube_host_write,&tube);
    bbc_machine_reset(&host);
    run(8000000);
    printf("Host output:\n%s\nHost PC=%04x parasite PC=%04x ROM=%d CTRL=%02x\n",output,
        bbc_cpu_get_pc(host.cpu),vrEmu6502GetPC(parasite.cpu),parasite.rom_enabled,tube.control);
    assert(!parasite.rom_enabled);
    assert(!memcmp(parasite.ram+0x8000,basic,16384));
    assert(strstr(output,"Acorn TUBE 6502 64K"));
    assert(strstr(output,"BASIC"));
    puts("PASS: OS 1.2 + DFS 2.26 + Tube ROM boot and BASIC transfer into parasite RAM");
    outlen=0;
    bbc_machine_break(&host,false);
    run(4000000);
    assert(strstr(output,"Acorn TUBE 6502 64K"));
    assert(!parasite.rom_enabled);
    puts("PASS: BREAK restarts both processors and returns through Tube boot");
    bbc_second_processor_destroy(&parasite);
    bbc_cpu_destroy(host.cpu); bbc_memory_destroy(host.mem);
    return 0;
}
