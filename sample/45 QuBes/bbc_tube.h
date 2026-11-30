#ifndef BBC_TUBE_H
#define BBC_TUBE_H
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Shared between host core 1 and parasite core 2; all access is serialized. */
typedef struct {
    uint8_t data[24], head, count, last;
    bool ready;
} bbc_tube_fifo_t;
typedef struct {
    unsigned lock;
    uint8_t control;
    bbc_tube_fifo_t hp[4], ph[4];
    unsigned reset_epoch;
    bool nmi_level, nmi_pending;
} bbc_tube_t;
void bbc_tube_init(bbc_tube_t *t);
void bbc_tube_reset(bbc_tube_t *t);
uint8_t bbc_tube_host_read(uint16_t address, void *ctx);
void bbc_tube_host_write(uint16_t address, uint8_t value, void *ctx);
bool bbc_tube_host_irq(bbc_tube_t *t);
/* Parasite calls below require lock ownership, including across one instruction. */
void bbc_tube_lock(bbc_tube_t *t);
void bbc_tube_unlock(bbc_tube_t *t);
uint8_t bbc_tube_parasite_read(bbc_tube_t *t, uint16_t address);
void bbc_tube_parasite_write(bbc_tube_t *t, uint16_t address, uint8_t value);
bool bbc_tube_parasite_irq(bbc_tube_t *t);
#ifdef __cplusplus
}
#endif
#endif
