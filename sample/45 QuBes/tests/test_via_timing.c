#include "m6522.h"
#include <assert.h>
#include <stdio.h>
void bbc_debug_log(const char *s,unsigned a,unsigned b) {(void)s;(void)a;(void)b;}
int main(void) {
    m6522_t v; m6522_init(&v,NULL);
    m6522_write(&v,M6522_REG_ACR,M6522_ACR_T1_CONTINUOUS);
    m6522_write(&v,M6522_REG_IER,0xc0);
    m6522_write(&v,M6522_REG_T1CL,1000&255);
    m6522_write(&v,M6522_REG_T1CH,1000>>8);
    unsigned count=0,last=0;
    for(unsigned i=1;i<=5000;i++) {
        m6522_tick(&v,1);
        if(v.ifr&M6522_IRQ_T1) {
            printf("T1 IRQ cycle %u\n",i);
            if(count) assert(i-last==1002);
            else assert(i>=1000 && i<=1010);
            last=i; ++count;
            (void)m6522_read(&v,M6522_REG_T1CL);
            assert(!(v.ifr&M6522_IRQ_T1));
        }
    }
    assert(count==4);
    puts("PASS: T1 reload survives LOAD pipeline; recurring IRQ every latch+2 clocks");
    return 0;
}
