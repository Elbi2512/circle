#ifndef BBC_SECOND_PROCESSOR_H
#define BBC_SECOND_PROCESSOR_H
#include "bbc_tube.h"
#include "vrEmu6502.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    VrEmu6502 *cpu;
    bbc_tube_t *tube;
    uint8_t ram[65536], rom[2048];
    bool rom_enabled;
    unsigned reset_epoch;
} bbc_second_processor_t;
/* One parasite, with dedicated callbacks independent of the host BBCCPU. */
bool bbc_second_processor_init(bbc_second_processor_t *p, bbc_tube_t *tube,
                               const uint8_t *rom, unsigned size);
void bbc_second_processor_destroy(bbc_second_processor_t *p);
int bbc_second_processor_step(bbc_second_processor_t *p);
#ifdef __cplusplus
}
#endif
#endif
