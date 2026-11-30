#include "bbc_second_processor.h"
#include <string.h>
static bbc_second_processor_t *parasite;
static uint8_t read_memory(uint16_t a, bool debug) {
    bbc_second_processor_t *p = parasite;
    if (a >= 0xfef8 && a <= 0xfeff) {
        if (debug) return 0xff; /* debugger must not consume Tube data */
        p->rom_enabled = false;
        return bbc_tube_parasite_read(p->tube, a);
    }
    /* In boot mode the 2K ROM is mirrored at F000-F7FF and F800-FFFF. */
    return p->rom_enabled && a >= 0xf000 ? p->rom[a & 0x7ff] : p->ram[a];
}
static void write_memory(uint16_t a, uint8_t v) {
    bbc_second_processor_t *p = parasite;
    if (a >= 0xfef8 && a <= 0xfeff) {
        p->rom_enabled = false;
        bbc_tube_parasite_write(p->tube, a, v);
    } else p->ram[a] = v;
}
bool bbc_second_processor_init(bbc_second_processor_t *p, bbc_tube_t *tube,
                               const uint8_t *rom, unsigned size) {
    if (!p || !tube || !rom || size != 2048 || parasite) return false;
    memset(p, 0, sizeof(*p));
    memcpy(p->rom, rom, size);
    p->tube = tube;
    p->rom_enabled = true;
    p->reset_epoch = tube->reset_epoch;
    parasite = p;
    p->cpu = vrEmu6502New(CPU_6502, read_memory, write_memory);
    if (!p->cpu) { parasite = 0; return false; }
    vrEmu6502Reset(p->cpu);
    return true;
}
void bbc_second_processor_destroy(bbc_second_processor_t *p) {
    if (p && p == parasite) {
        vrEmu6502Destroy(p->cpu);
        p->cpu = 0;
        parasite = 0;
    }
}
int bbc_second_processor_step(bbc_second_processor_t *p) {
    if (!p || p != parasite || !p->cpu) return 0;
    bbc_tube_t *t = p->tube;
    bbc_tube_lock(t);
    if (p->reset_epoch != t->reset_epoch) {
        p->reset_epoch = t->reset_epoch;
        p->rom_enabled = true;
        *vrEmu6502Int(p->cpu) = IntCleared;
        *vrEmu6502Nmi(p->cpu) = IntCleared;
        vrEmu6502Reset(p->cpu);
        t->nmi_pending = false;
    }
    int cycles = 1;
    if (!(t->control & 0x20)) {
        *vrEmu6502Int(p->cpu) = bbc_tube_parasite_irq(t) ? IntRequested : IntCleared;
        if (t->nmi_pending) {
            *vrEmu6502Nmi(p->cpu) = IntRequested;
            t->nmi_pending = false;
        }
        bool boot_clock = p->rom_enabled;
        cycles = vrEmu6502InstCycle(p->cpu);
        if (boot_clock) cycles *= 16; /* 187.5 kHz during ROM copy, then 3 MHz */
    }
    bbc_tube_unlock(t);
    return cycles > 0 ? cycles : 1;
}
