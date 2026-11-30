#include "bbc_tube.h"
#include <string.h>

/* Tube control: Q host IRQ, I/J parasite IRQ, M parasite NMI,
 * V two-byte R3 transfers, P parasite reset, T clear FIFOs, S set/clear. */
void bbc_tube_lock(bbc_tube_t *t) {
    while (__atomic_exchange_n(&t->lock, 1u, __ATOMIC_ACQUIRE)) {
#if defined(__aarch64__)
        __asm__ volatile("yield");
#endif
    }
}
void bbc_tube_unlock(bbc_tube_t *t) {
    __atomic_store_n(&t->lock, 0u, __ATOMIC_RELEASE);
}
static unsigned threshold(const bbc_tube_t *t, unsigned r) {
    return r == 2 && (t->control & 0x10) ? 2 : 1;
}
static void lines(bbc_tube_t *t) {
    bool nmi = (t->control & 8) &&
        (t->hp[2].ready || t->ph[2].count == 0);
    if (nmi && !t->nmi_level) t->nmi_pending = true;
    t->nmi_level = nmi;
}
static void clear_fifos(bbc_tube_t *t) {
    memset(t->hp, 0, sizeof(t->hp));
    memset(t->ph, 0, sizeof(t->ph));
    /* R3 powers up with a dummy byte towards the host. */
    t->ph[2].count = 1;
    t->ph[2].ready = true;
    t->nmi_level = t->nmi_pending = false;
}
void bbc_tube_init(bbc_tube_t *t) {
    memset(t, 0, sizeof(*t));
    clear_fifos(t);
}
void bbc_tube_reset(bbc_tube_t *t) {
    bbc_tube_lock(t);
    t->control = 0;
    clear_fifos(t);
    ++t->reset_epoch;
    bbc_tube_unlock(t);
}
static uint8_t status(bbc_tube_t *t, bool host, unsigned r) {
    bbc_tube_fifo_t *in = host ? &t->ph[r] : &t->hp[r];
    bbc_tube_fifo_t *out = host ? &t->hp[r] : &t->ph[r];
    unsigned cap = !host && r == 0 ? 24 : threshold(t, r);
    uint8_t low = r == 0 ? (t->control & 0x3f) : 0x3f;
    /* R3 handshakes a complete unit: space returns only when drained. */
    bool room = r == 2 ? !out->ready : out->count < cap;
    return low | (in->ready ? 0x80 : 0) | (room ? 0x40 : 0);
}
static uint8_t receive(bbc_tube_t *t, bool host, unsigned r) {
    bbc_tube_fifo_t *f = host ? &t->ph[r] : &t->hp[r];
    uint8_t v = f->last;
    if (f->count) {
        v = f->data[f->head];
        f->head = (f->head + 1) % 24;
        --f->count;
        if (!f->count) f->ready = false;
    }
    lines(t);
    return v;
}
static void send(bbc_tube_t *t, bool host, unsigned r, uint8_t v) {
    bbc_tube_fifo_t *f = host ? &t->hp[r] : &t->ph[r];
    unsigned cap = !host && r == 0 ? 24 : (r == 2 ? 2 : 1);
    f->last = v;
    if (f->count < cap) {
        f->data[(f->head + f->count) % 24] = v;
        ++f->count;
        if (f->count >= threshold(t, r)) f->ready = true;
    }
    lines(t);
}
uint8_t bbc_tube_host_read(uint16_t address, void *ctx) {
    bbc_tube_t *t = ctx;
    unsigned r = (address & 7) >> 1;
    bbc_tube_lock(t);
    uint8_t v = address & 1 ? receive(t, true, r) : status(t, true, r);
    bbc_tube_unlock(t);
    return v;
}
void bbc_tube_host_write(uint16_t address, uint8_t value, void *ctx) {
    bbc_tube_t *t = ctx;
    bbc_tube_lock(t);
    if ((address & 7) == 0) {
        uint8_t old = t->control;
        if (value & 0x80) t->control |= value & 0x7f;
        else t->control &= ~(value & 0x7f);
        if ((value & 0xc0) == 0xc0) clear_fifos(t);
        if ((t->control & 0x20) && !(old & 0x20)) ++t->reset_epoch;
        lines(t);
    } else if (address & 1) send(t, true, (address & 7) >> 1, value);
    bbc_tube_unlock(t);
}
uint8_t bbc_tube_parasite_read(bbc_tube_t *t, uint16_t address) {
    unsigned r = (address & 7) >> 1;
    return address & 1 ? receive(t, false, r) : status(t, false, r);
}
void bbc_tube_parasite_write(bbc_tube_t *t, uint16_t address, uint8_t value) {
    if (address & 1) send(t, false, (address & 7) >> 1, value);
}
bool bbc_tube_host_irq(bbc_tube_t *t) {
    bbc_tube_lock(t);
    bool irq = (t->control & 1) && t->ph[3].ready;
    bbc_tube_unlock(t);
    return irq;
}
bool bbc_tube_parasite_irq(bbc_tube_t *t) {
    return ((t->control & 2) && t->hp[0].ready) ||
           ((t->control & 4) && t->hp[3].ready);
}
