#define USE_HW_GPIO 0
#include "kernel.h"
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <circle/fs/fat/fatfs.h>
#include <circle/util.h>
#include <circle/timer.h>
#include <fatfs/ff.h>
#include <circle/bcm2835.h>
#include <circle/memio.h>

#include <circle/string.h>
#include <circle/logger.h>
#include "atomemulator.h"
#include "AtomMC.h"
#ifdef debugger
#include "debugger.h"
#endif

#include <string.h> // Voor memset

// Atomulator start standaard in NTSC (262 lijnen, 60 Hz). Definieer
// ATOM_PAL_TIMING=1 bij het bouwen om PAL (312 lijnen, 50 Hz) te kiezen.
#ifndef ATOM_PAL_TIMING
#define ATOM_PAL_TIMING 0
#endif
#include <stdlib.h> // Voor rand
#include <circle/types.h>
#if USE_HW_GPIO
#include <circle/bcm2835.h>
#include <circle/memio.h>
#include <circle/spinlock.h>

#define PIN_PHI2 4
#define PIN_RW 12
// Register offsets ten opzichte van ARM_GPIO_GPFSEL0
#define GPIO_GPFSEL0 ARM_GPIO_GPFSEL0
#define GPIO_GPFSEL1 (ARM_GPIO_GPFSEL0 + 0x04)
#define GPIO_GPFSEL2 (ARM_GPIO_GPFSEL0 + 0x08)

static void GpioInitPins(void);
static void GpioSetAddress(uint16_t addr);
static void GpioSetA15(int v);
static void GpioSetRW(int v);
static void GpioSetDataDirectionOut(void);
static void GpioSetDataDirectionIn(void);
static void GpioSetData(uint8_t val);
static uint8_t GpioReadData(void);
static void GpioSyncControlInputs(class CAtomEmulator *pEmu);

// Spinlock om te voorkomen dat de actieve toetsenbord-core en de hardware-core
// exact gelijktijdig de fysieke GPIO-pinnen aansturen
static CSpinLock s_GpioBusLock;
#endif

#define RR_bit_set(flag) ((m_RR_enables & (flag)) != 0)
extern CWelcomeAnimation g_WelcomeAnim;
#ifdef debugger
const unsigned char Invader[4886] = {
    0x53, 0x41, 0x43, 0x45, 0x49, 0x4E, 0x56, 0x41, 0x44, 0x45, 0x52, 0x53,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x29, 0x86, 0xCE, 0x00, 0x13, 0x0D, 0x00,
    0x00, 0x52, 0x45, 0x4D, 0x20, 0x2F, 0x2F, 0x53, 0x50, 0x41, 0x43, 0x45,
    0x20, 0x49, 0x4E, 0x56, 0x41, 0x44, 0x45, 0x52, 0x53, 0x2F, 0x2F, 0x20,
    0x56, 0x35, 0x0D, 0x00, 0x03, 0x3F, 0x23, 0x30, 0x30, 0x30, 0x38, 0x3D,
    0x23, 0x31, 0x0D, 0x00, 0x05, 0x50, 0x2E, 0x24, 0x31, 0x32, 0x22, 0x20,
    0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x73, 0x70, 0x61, 0x63, 0x65, 0x80,
    0x69, 0x6E, 0x76, 0x61, 0x64, 0x65, 0x72, 0x73, 0x22, 0x27, 0x0D, 0x00,
    0x0A, 0x48, 0x3D, 0x30, 0x3B, 0x40, 0x3D, 0x30, 0x3B, 0x5A, 0x3D, 0x23,
    0x42, 0x30, 0x30, 0x32, 0x3B, 0x47, 0x2E, 0x61, 0x0D, 0x00, 0xFA, 0x66,
    0x4D, 0x3D, 0x32, 0x3B, 0x42, 0x3D, 0x38, 0x3B, 0x41, 0x3D, 0x23, 0x38,
    0x32, 0x30, 0x31, 0x3B, 0x4F, 0x3D, 0x30, 0x3B, 0x53, 0x3D, 0x30, 0x3B,
    0x3F, 0x23, 0x32, 0x38, 0x31, 0x31, 0x3D, 0x2D, 0x31, 0x0D, 0x01, 0x04,
    0x21, 0x23, 0x32, 0x38, 0x30, 0x30, 0x3D, 0x23, 0x33, 0x32, 0x30, 0x30,
    0x30, 0x30, 0x30, 0x30, 0x3B, 0x21, 0x23, 0x32, 0x38, 0x30, 0x34, 0x3D,
    0x52, 0x2E, 0x26, 0x23, 0x46, 0x46, 0x46, 0x46, 0x0D, 0x01, 0x13, 0x63,
    0x46, 0x2E, 0x49, 0x3D, 0x23, 0x32, 0x38, 0x44, 0x36, 0x54, 0x4F, 0x23,
    0x32, 0x38, 0x46, 0x46, 0x3B, 0x3F, 0x49, 0x3D, 0x30, 0x3B, 0x4E, 0x2E,
    0x0D, 0x01, 0x15, 0x49, 0x46, 0x42, 0x3C, 0x32, 0x30, 0x42, 0x3D, 0x42,
    0x2B, 0x32, 0x3B, 0x3F, 0x23, 0x33, 0x33, 0x33, 0x37, 0x3D, 0x42, 0x3B,
    0x3F, 0x23, 0x33, 0x39, 0x46, 0x42, 0x3D, 0x42, 0x3B, 0x3F, 0x23, 0x33,
    0x41, 0x42, 0x32, 0x3D, 0x42, 0x3B, 0x3F, 0x23, 0x33, 0x34, 0x45, 0x44,
    0x3D, 0x42, 0x0D, 0x01, 0x18, 0x43, 0x3D, 0x30, 0x3B, 0x46, 0x2E, 0x49,
    0x3D, 0x30, 0x54, 0x4F, 0x23, 0x38, 0x30, 0x30, 0x53, 0x2E, 0x23, 0x32,
    0x30, 0x30, 0x0D, 0x01, 0x1B, 0x46, 0x2E, 0x4A, 0x3D, 0x30, 0x54, 0x4F,
    0x31, 0x38, 0x53, 0x2E, 0x32, 0x0D, 0x01, 0x1D, 0x4B, 0x3D, 0x41, 0x2B,
    0x49, 0x2B, 0x4A, 0x20, 0x0D, 0x01, 0x22, 0x43, 0x3F, 0x23, 0x32, 0x38,
    0x37, 0x32, 0x3D, 0x4B, 0x26, 0x23, 0x46, 0x46, 0x3B, 0x43, 0x3F, 0x23,
    0x32, 0x38, 0x37, 0x33, 0x3D, 0x28, 0x4B, 0x26, 0x23, 0x46, 0x46, 0x30,
    0x30, 0x29, 0x2F, 0x32, 0x35, 0x36, 0x0D, 0x01, 0x25, 0x43, 0x3D, 0x43,
    0x2B, 0x32, 0x3B, 0x4E, 0x2E, 0x3B, 0x4E, 0x2E, 0x3B, 0x49, 0x46, 0x41,
    0x3E, 0x23, 0x38, 0x38, 0x30, 0x30, 0x3B, 0x41, 0x3D, 0x23, 0x38, 0x32,
    0x30, 0x31, 0x0D, 0x01, 0x27, 0x49, 0x46, 0x53, 0x3C, 0x32, 0x4D, 0x3D,
    0x4D, 0x2B, 0x31, 0x3B, 0x53, 0x3D, 0x53, 0x2B, 0x31, 0x0D, 0x01, 0x2C,
    0x3F, 0x23, 0x32, 0x38, 0x30, 0x30, 0x3D, 0x30, 0x3B, 0x21, 0x23, 0x32,
    0x38, 0x30, 0x38, 0x3D, 0x23, 0x31, 0x30, 0x34, 0x3B, 0x21, 0x23, 0x32,
    0x38, 0x30, 0x43, 0x3D, 0x23, 0x33, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
    0x30, 0x0D, 0x01, 0x31, 0x43, 0x4C, 0x45, 0x41, 0x52, 0x34, 0x3B, 0x54,
    0x3D, 0x23, 0x39, 0x30, 0x30, 0x30, 0x0D, 0x01, 0x4A, 0x46, 0x2E, 0x49,
    0x3D, 0x32, 0x54, 0x4F, 0x23, 0x31, 0x45, 0x53, 0x2E, 0x38, 0x3B, 0x54,
    0x21, 0x49, 0x3D, 0x23, 0x46, 0x46, 0x46, 0x46, 0x30, 0x30, 0x3B, 0x4E,
    0x2E, 0x0D, 0x01, 0x4C, 0x46, 0x2E, 0x49, 0x3D, 0x23, 0x32, 0x32, 0x54,
    0x4F, 0x23, 0x33, 0x45, 0x53, 0x2E, 0x38, 0x3B, 0x54, 0x21, 0x49, 0x3D,
    0x23, 0x38, 0x30, 0x46, 0x46, 0x46, 0x46, 0x30, 0x31, 0x3B, 0x4E, 0x2E,
    0x0D, 0x01, 0x4E, 0x46, 0x2E, 0x49, 0x3D, 0x23, 0x34, 0x32, 0x54, 0x4F,
    0x23, 0x35, 0x45, 0x53, 0x2E, 0x38, 0x3B, 0x54, 0x21, 0x49, 0x3D, 0x23,
    0x43, 0x30, 0x46, 0x46, 0x46, 0x46, 0x30, 0x33, 0x3B, 0x4E, 0x2E, 0x0D,
    0x01, 0x50, 0x46, 0x2E, 0x49, 0x3D, 0x23, 0x36, 0x32, 0x54, 0x4F, 0x23,
    0x37, 0x45, 0x53, 0x2E, 0x38, 0x3B, 0x54, 0x21, 0x49, 0x3D, 0x23, 0x45,
    0x30, 0x46, 0x46, 0x46, 0x46, 0x30, 0x37, 0x3B, 0x4E, 0x2E, 0x0D, 0x01,
    0x52, 0x46, 0x2E, 0x49, 0x3D, 0x23, 0x38, 0x32, 0x54, 0x4F, 0x23, 0x39,
    0x45, 0x53, 0x2E, 0x38, 0x3B, 0x54, 0x21, 0x49, 0x3D, 0x23, 0x46, 0x30,
    0x46, 0x46, 0x46, 0x46, 0x30, 0x46, 0x3B, 0x4E, 0x2E, 0x0D, 0x01, 0x54,
    0x46, 0x2E, 0x49, 0x3D, 0x23, 0x41, 0x32, 0x54, 0x4F, 0x23, 0x42, 0x45,
    0x53, 0x2E, 0x38, 0x3B, 0x54, 0x21, 0x49, 0x3D, 0x23, 0x46, 0x38, 0x46,
    0x46, 0x46, 0x46, 0x31, 0x46, 0x3B, 0x4E, 0x2E, 0x0D, 0x01, 0x56, 0x46,
    0x2E, 0x49, 0x3D, 0x23, 0x43, 0x32, 0x54, 0x4F, 0x23, 0x44, 0x45, 0x53,
    0x2E, 0x38, 0x3B, 0x54, 0x21, 0x49, 0x3D, 0x23, 0x46, 0x43, 0x46, 0x46,
    0x46, 0x46, 0x33, 0x46, 0x3B, 0x4E, 0x2E, 0x0D, 0x01, 0x58, 0x46, 0x2E,
    0x49, 0x3D, 0x23, 0x45, 0x32, 0x54, 0x4F, 0x23, 0x46, 0x45, 0x53, 0x2E,
    0x38, 0x3B, 0x54, 0x21, 0x49, 0x3D, 0x23, 0x46, 0x45, 0x46, 0x46, 0x46,
    0x46, 0x37, 0x46, 0x3B, 0x4E, 0x2E, 0x0D, 0x01, 0x5A, 0x46, 0x2E, 0x49,
    0x3D, 0x23, 0x31, 0x30, 0x32, 0x54, 0x4F, 0x23, 0x33, 0x37, 0x45, 0x53,
    0x2E, 0x38, 0x3B, 0x54, 0x21, 0x49, 0x3D, 0x2D, 0x31, 0x3B, 0x4E, 0x2E,
    0x0D, 0x01, 0x5C, 0x46, 0x2E, 0x49, 0x3D, 0x23, 0x33, 0x38, 0x32, 0x54,
    0x4F, 0x23, 0x34, 0x37, 0x46, 0x53, 0x2E, 0x38, 0x3B, 0x54, 0x21, 0x49,
    0x3D, 0x23, 0x46, 0x46, 0x30, 0x30, 0x30, 0x30, 0x46, 0x46, 0x3B, 0x4E,
    0x2E, 0x0D, 0x01, 0x5D, 0x49, 0x46, 0x4D, 0x3C, 0x32, 0x47, 0x2E, 0x62,
    0x0D, 0x01, 0x5E, 0x46, 0x2E, 0x49, 0x3D, 0x32, 0x54, 0x4F, 0x4D, 0x3B,
    0x51, 0x3D, 0x49, 0x2A, 0x31, 0x32, 0x2D, 0x39, 0x3B, 0x4D, 0x4F, 0x56,
    0x45, 0x51, 0x2C, 0x32, 0x3B, 0x44, 0x52, 0x41, 0x57, 0x28, 0x51, 0x2B,
    0x34, 0x29, 0x2C, 0x36, 0x3B, 0x44, 0x52, 0x41, 0x57, 0x28, 0x51, 0x2B,
    0x38, 0x29, 0x2C, 0x32, 0x3B, 0x4E, 0x2E, 0x0D, 0x01, 0x68, 0x62, 0x46,
    0x2E, 0x49, 0x3D, 0x30, 0x54, 0x4F, 0x4F, 0x3B, 0x51, 0x3D, 0x32, 0x35,
    0x30, 0x2D, 0x49, 0x2A, 0x36, 0x3B, 0x4D, 0x4F, 0x56, 0x45, 0x51, 0x2C,
    0x30, 0x3B, 0x44, 0x52, 0x41, 0x57, 0x51, 0x2C, 0x36, 0x3B, 0x44, 0x52,
    0x41, 0x57, 0x28, 0x51, 0x2D, 0x32, 0x29, 0x2C, 0x36, 0x3B, 0x4E, 0x2E,
    0x0D, 0x01, 0x86, 0x4C, 0x49, 0x2E, 0x23, 0x33, 0x41, 0x30, 0x39, 0x0D,
    0x01, 0x90, 0x4C, 0x49, 0x2E, 0x23, 0x33, 0x41, 0x34, 0x35, 0x0D, 0x01,
    0xF4, 0x65, 0x49, 0x46, 0x3F, 0x23, 0x32, 0x38, 0x30, 0x36, 0x3C, 0x3E,
    0x30, 0x3B, 0x47, 0x2E, 0x6F, 0x0D, 0x02, 0x8A, 0x49, 0x46, 0x3F, 0x23,
    0x32, 0x38, 0x30, 0x33, 0x3D, 0x30, 0x3B, 0x3F, 0x23, 0x32, 0x38, 0x30,
    0x33, 0x3D, 0x35, 0x30, 0x3B, 0x41, 0x3D, 0x41, 0x2B, 0x23, 0x31, 0x30,
    0x30, 0x3B, 0x4F, 0x3D, 0x4F, 0x2B, 0x31, 0x3B, 0x47, 0x2E, 0x63, 0x0D,
    0x07, 0xD0, 0x6F, 0x3F, 0x23, 0x32, 0x38, 0x30, 0x36, 0x3D, 0x30, 0x3B,
    0x3F, 0x23, 0x37, 0x31, 0x3D, 0x23, 0x39, 0x35, 0x0D, 0x07, 0xDA, 0x46,
    0x2E, 0x4A, 0x3D, 0x30, 0x54, 0x4F, 0x31, 0x30, 0x30, 0x3B, 0x3F, 0x5A,
    0x3D, 0x3F, 0x5A, 0x3A, 0x28, 0x52, 0x2E, 0x26, 0x34, 0x29, 0x3B, 0x4E,
    0x2E, 0x0D, 0x07, 0xDF, 0x3F, 0x23, 0x37, 0x30, 0x3D, 0x3F, 0x23, 0x32,
    0x38, 0x30, 0x38, 0x3B, 0x46, 0x2E, 0x4A, 0x3D, 0x30, 0x54, 0x4F, 0x32,
    0x3B, 0x4C, 0x49, 0x2E, 0x23, 0x33, 0x30, 0x30, 0x38, 0x3B, 0x3F, 0x23,
    0x37, 0x30, 0x3D, 0x3F, 0x23, 0x37, 0x30, 0x2B, 0x31, 0x3B, 0x4E, 0x2E,
    0x0D, 0x07, 0xE4, 0x4D, 0x3D, 0x4D, 0x2D, 0x31, 0x3B, 0x49, 0x46, 0x4D,
    0x3C, 0x31, 0x3B, 0x47, 0x2E, 0x64, 0x0D, 0x07, 0xE6, 0x51, 0x3D, 0x4D,
    0x2A, 0x31, 0x32, 0x2B, 0x33, 0x3B, 0x4D, 0x4F, 0x56, 0x45, 0x51, 0x2C,
    0x32, 0x3B, 0x50, 0x4C, 0x4F, 0x54, 0x37, 0x2C, 0x28, 0x51, 0x2B, 0x34,
    0x29, 0x2C, 0x36, 0x3B, 0x50, 0x4C, 0x4F, 0x54, 0x37, 0x2C, 0x28, 0x51,
    0x2B, 0x38, 0x29, 0x2C, 0x32, 0x0D, 0x07, 0xE9, 0x3F, 0x23, 0x32, 0x38,
    0x30, 0x38, 0x3D, 0x34, 0x3B, 0x4C, 0x49, 0x2E, 0x28, 0x23, 0x33, 0x41,
    0x35, 0x36, 0x2B, 0x31, 0x37, 0x2A, 0x3F, 0x23, 0x32, 0x38, 0x30, 0x45,
    0x29, 0x3B, 0x47, 0x2E, 0x65, 0x0D, 0x07, 0xEE, 0x64, 0x46, 0x2E, 0x49,
    0x3D, 0x30, 0x54, 0x4F, 0x31, 0x32, 0x30, 0x3B, 0x57, 0x41, 0x49, 0x54,
    0x3B, 0x4E, 0x2E, 0x3B, 0x4B, 0x3D, 0x21, 0x23, 0x32, 0x38, 0x30, 0x31,
    0x26, 0x23, 0x46, 0x46, 0x46, 0x46, 0x0D, 0x07, 0xF3, 0x50, 0x2E, 0x24,
    0x31, 0x32, 0x22, 0x59, 0x4F, 0x55, 0x52, 0x20, 0x53, 0x43, 0x4F, 0x52,
    0x45, 0x20, 0x22, 0x4B, 0x22, 0x20, 0x20, 0x41, 0x52, 0x4D, 0x59, 0x20,
    0x22, 0x4F, 0x2B, 0x31, 0x27, 0x0D, 0x07, 0xF5, 0x6E, 0x49, 0x46, 0x4B,
    0x3E, 0x48, 0x3B, 0x48, 0x3D, 0x4B, 0x20, 0x0D, 0x07, 0xF8, 0x50, 0x2E,
    0x22, 0x48, 0x49, 0x47, 0x48, 0x45, 0x53, 0x54, 0x20, 0x53, 0x43, 0x4F,
    0x52, 0x45, 0x20, 0x22, 0x48, 0x27, 0x27, 0x0D, 0x08, 0x0C, 0x61, 0x50,
    0x2E, 0x27, 0x22, 0xA1, 0xBF, 0xCF, 0xA2, 0x20, 0x20, 0x20, 0x20, 0xA7,
    0xDF, 0xDF, 0xAB, 0x20, 0x20, 0x20, 0x20, 0xC9, 0xAF, 0xAF, 0xB6, 0x22,
    0x27, 0x22, 0xDD, 0xBF, 0xCF, 0xDE, 0x20, 0x20, 0x20, 0x20, 0xDD, 0xBF,
    0xCF, 0xDE, 0x20, 0x20, 0x20, 0x20, 0xDF, 0xD7, 0xDB, 0xDF, 0x20, 0x20,
    0x20, 0xBD, 0xD7, 0xD7, 0xA8, 0x22, 0x27, 0x0D, 0x08, 0x16, 0x50, 0x2E,
    0x22, 0xA0, 0xC8, 0xB4, 0xA0, 0x20, 0x20, 0x20, 0x20, 0xB4, 0xA8, 0xA4,
    0xC8, 0x20, 0x20, 0x20, 0x20, 0xB0, 0xC8, 0xB4, 0xC0, 0x22, 0x27, 0x27,
    0x0D, 0x08, 0x20, 0x50, 0x2E, 0x27, 0x22, 0x20, 0x33, 0x30, 0x20, 0x20,
    0x20, 0x20, 0x20, 0x20, 0x32, 0x30, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
    0x31, 0x30, 0x20, 0x20, 0x20, 0x20, 0x3F, 0x3F, 0x3F, 0x22, 0x27, 0x27,
    0x0D, 0x08, 0x43, 0x50, 0x2E, 0x22, 0x20, 0x4C, 0x45, 0x46, 0x54, 0x20,
    0x3A, 0x20, 0x43, 0x54, 0x52, 0x4C, 0x22, 0x27, 0x22, 0x52, 0x49, 0x47,
    0x48, 0x54, 0x20, 0x3A, 0x20, 0x53, 0x48, 0x49, 0x46, 0x54, 0x22, 0x27,
    0x22, 0x20, 0x46, 0x49, 0x52, 0x45, 0x20, 0x3A, 0x20, 0x52, 0x45, 0x50,
    0x54, 0x22, 0x27, 0x0D, 0x08, 0x48, 0x50, 0x2E, 0x27, 0x22, 0x50, 0x52,
    0x45, 0x53, 0x53, 0x20, 0x53, 0x50, 0x41, 0x43, 0x45, 0x20, 0x54, 0x4F,
    0x20, 0x53, 0x54, 0x41, 0x52, 0x54, 0x22, 0x0D, 0x08, 0x98, 0x4C, 0x49,
    0x2E, 0x23, 0x46, 0x46, 0x45, 0x33, 0x3B, 0x47, 0x2E, 0x66, 0x0D, 0x00,
    0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
    0x20, 0x20, 0x20, 0x20, 0x20, 0x39, 0x38, 0x31, 0x0D, 0xFF, 0x3B, 0x52,
    0x45, 0x50, 0x54, 0x22, 0x27, 0x0D, 0x08, 0x48, 0x50, 0x2E, 0x27, 0x22,
    0x50, 0x52, 0x45, 0x53, 0x53, 0x20, 0x4B, 0x45, 0x59, 0x20, 0x54, 0x4F,
    0x20, 0x53, 0x54, 0x41, 0x52, 0x54, 0x22, 0x0D, 0x08, 0x98, 0x4C, 0x49,
    0x2E, 0x23, 0x46, 0x46, 0x45, 0x33, 0x3B, 0x47, 0x2E, 0x66, 0x0D, 0x00,
    0x00, 0x20, 0x28, 0x43, 0x29, 0x20, 0x41, 0x43, 0x4F, 0x52, 0x4E, 0x53,
    0x4F, 0x46, 0x54, 0x20, 0x31, 0x39, 0x38, 0x31, 0x0D, 0xFF, 0x46, 0x31,
    0x0D, 0xFF, 0x43, 0x29, 0x20, 0x41, 0x43, 0x4F, 0x52, 0x4E, 0x53, 0x4F,
    0x46, 0x54, 0x20, 0x31, 0x39, 0x38, 0x31, 0x0D, 0xFF, 0x46, 0x20, 0x0D,
    0xFF, 0x20, 0x3B, 0x47, 0x2E, 0x66, 0x0D, 0xFF, 0x46, 0x0D, 0xFF, 0x20,
    0x33, 0x00, 0x00, 0xF0, 0x00, 0x1F, 0xFF, 0x80, 0x3F, 0xFF, 0xC0, 0x73,
    0x33, 0xE0, 0xF3, 0x33, 0xF0, 0x7F, 0xFF, 0xE0, 0x35, 0x55, 0xC0, 0x1F,
    0xFF, 0x80, 0x00, 0x0F, 0x00, 0x01, 0xFF, 0xF8, 0x03, 0xFF, 0xFC, 0x07,
    0xCC, 0xCE, 0x0F, 0xCC, 0xCF, 0x07, 0xFF, 0xFE, 0x03, 0xAA, 0xAC, 0x01,
    0xFF, 0xF8, 0x00, 0xC0, 0x00, 0x00, 0xC0, 0x00, 0x03, 0xF0, 0x00, 0x07,
    0xF8, 0x00, 0x0F, 0xFC, 0x00, 0x0F, 0xFC, 0x00, 0x0F, 0xFC, 0x00, 0x0F,
    0xFC, 0x00, 0x00, 0x30, 0x00, 0x00, 0x30, 0x00, 0x00, 0xFC, 0x00, 0x01,
    0xFE, 0x00, 0x03, 0xFF, 0x00, 0x03, 0xFF, 0x00, 0x03, 0xFF, 0x00, 0x03,
    0xFF, 0x00, 0x00, 0x0C, 0x00, 0x00, 0x0C, 0x00, 0x00, 0x3F, 0x00, 0x00,
    0x7F, 0x80, 0x00, 0xFF, 0xC0, 0x00, 0xFF, 0xC0, 0x00, 0xFF, 0xC0, 0x00,
    0xFF, 0xC0, 0x00, 0x03, 0x00, 0x00, 0x03, 0x00, 0x00, 0x0F, 0xC0, 0x00,
    0x1F, 0xE0, 0x00, 0x3F, 0xF0, 0x00, 0x3F, 0xF0, 0x00, 0x3F, 0xF0, 0x00,
    0x3F, 0xF0, 0x18, 0x98, 0x69, 0x20, 0xA8, 0xA9, 0x00, 0x60, 0xA0, 0x00,
    0x18, 0xAD, 0x02, 0xB0, 0x30, 0xFB, 0x98, 0x91, 0x70, 0x20, 0x00, 0x30,
    0x90, 0xF9, 0x18, 0x60, 0xA0, 0x00, 0xAD, 0x02, 0xB0, 0x30, 0xFB, 0xA9,
    0x24, 0x91, 0x70, 0xA0, 0x20, 0xA9, 0x3C, 0x91, 0x70, 0xA0, 0x40, 0x91,
    0x70, 0xA0, 0x60, 0xA9, 0x18, 0x91, 0x70, 0xA0, 0x00, 0x60, 0xA0, 0x00,
    0xAD, 0x02, 0xB0, 0x30, 0xFB, 0xAD, 0x10, 0x28, 0x91, 0x70, 0xA0, 0x20,
    0x91, 0x70, 0xA0, 0x40, 0x91, 0x70, 0xA0, 0x60, 0x91, 0x70, 0xA0, 0x00,
    0x60, 0xA0, 0x00, 0xAD, 0x02, 0xB0, 0x30, 0xFB, 0xA9, 0x10, 0x91, 0x70,
    0xA0, 0x20, 0x91, 0x70, 0xA9, 0x08, 0xA0, 0x40, 0x91, 0x70, 0xA0, 0x60,
    0x91, 0x70, 0xA9, 0x10, 0xA0, 0x80, 0x91, 0x70, 0xA0, 0xA0, 0x91, 0x70,
    0xA9, 0x08, 0xA0, 0xC0, 0x91, 0x70, 0xA0, 0xE0, 0x91, 0x70, 0xA0, 0x00,
    0x60, 0xA0, 0x00, 0x18, 0xAD, 0x02, 0xB0, 0x30, 0xFB, 0xA9, 0x18, 0x91,
    0x70, 0x20, 0x00, 0x30, 0xA9, 0x3C, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9,
    0x7E, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0xDB, 0x91, 0x70, 0x20, 0x00,
    0x30, 0xA9, 0xFF, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0x7E, 0x91, 0x70,
    0x20, 0x00, 0x30, 0xA9, 0x24, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0x24,
    0x91, 0x70, 0x20, 0x00, 0x30, 0x60, 0xA0, 0x00, 0x18, 0xAD, 0x02, 0xB0,
    0x30, 0xFB, 0xA9, 0x3C, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0x7E, 0x91,
    0x70, 0x20, 0x00, 0x30, 0xA9, 0xFF, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9,
    0xDB, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0xFF, 0x91, 0x70, 0x20, 0x00,
    0x30, 0xA9, 0x7E, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0x42, 0x91, 0x70,
    0x20, 0x00, 0x30, 0xA9, 0x66, 0x91, 0x70, 0x20, 0x00, 0x30, 0x60, 0xA0,
    0x00, 0x18, 0xAD, 0x02, 0xB0, 0x30, 0xFB, 0xA9, 0x81, 0x91, 0x70, 0x20,
    0x00, 0x30, 0xA9, 0xBD, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0x7E, 0x91,
    0x70, 0x20, 0x00, 0x30, 0xA9, 0xFF, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9,
    0xDB, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0xFF, 0x91, 0x70, 0x20, 0x00,
    0x30, 0xA9, 0x66, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0x24, 0x91, 0x70,
    0x20, 0x00, 0x30, 0x60, 0xA0, 0x00, 0x18, 0xAD, 0x02, 0xB0, 0x30, 0xFB,
    0xA9, 0x18, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0x3C, 0x91, 0x70, 0x20,
    0x00, 0x30, 0xA9, 0x7E, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0xDB, 0x91,
    0x70, 0x20, 0x00, 0x30, 0xA9, 0xFF, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9,
    0x7E, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0x42, 0x91, 0x70, 0x20, 0x00,
    0x30, 0xA9, 0x81, 0x91, 0x70, 0x20, 0x00, 0x30, 0x60, 0xA0, 0x00, 0x18,
    0xAD, 0x02, 0xB0, 0x30, 0xFB, 0xA9, 0x3C, 0x91, 0x70, 0x20, 0x00, 0x30,
    0xA9, 0x7E, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0xFF, 0x91, 0x70, 0x20,
    0x00, 0x30, 0xA9, 0xDB, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0xFF, 0x91,
    0x70, 0x20, 0x00, 0x30, 0xA9, 0x7E, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9,
    0x42, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0xC3, 0x91, 0x70, 0x20, 0x00,
    0x30, 0x60, 0xA0, 0x00, 0x18, 0xAD, 0x02, 0xB0, 0x30, 0xFB, 0xA9, 0x81,
    0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0xBD, 0x91, 0x70, 0x20, 0x00, 0x30,
    0xA9, 0x7E, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0xFF, 0x91, 0x70, 0x20,
    0x00, 0x30, 0xA9, 0xDB, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0xFF, 0x91,
    0x70, 0x20, 0x00, 0x30, 0xA9, 0xC3, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9,
    0x81, 0x91, 0x70, 0x20, 0x00, 0x30, 0x60, 0xBD, 0x70, 0x2F, 0x91, 0x70,
    0xE8, 0xC8, 0xBD, 0x70, 0x2F, 0x91, 0x70, 0xE8, 0xC8, 0xBD, 0x70, 0x2F,
    0x91, 0x70, 0xE8, 0x60, 0xAD, 0x02, 0xB0, 0x30, 0xFB, 0xA0, 0x00, 0x20,
    0x09, 0x32, 0xA0, 0x20, 0x20, 0x09, 0x32, 0xA0, 0x40, 0x20, 0x09, 0x32,
    0xA0, 0x60, 0x20, 0x09, 0x32, 0xA0, 0x80, 0x20, 0x09, 0x32, 0xA0, 0xA0,
    0x20, 0x09, 0x32, 0xA0, 0xC0, 0x20, 0x09, 0x32, 0xA0, 0xE0, 0x20, 0x09,
    0x32, 0x60, 0xAD, 0x06, 0x28, 0xF0, 0x01, 0x60, 0xAD, 0x01, 0xB0, 0xC9,
    0xFF, 0xD0, 0x03, 0x4C, 0xB1, 0x32, 0x8D, 0x07, 0x28, 0xAD, 0x04, 0x28,
    0x29, 0x48, 0x69, 0x38, 0x0A, 0x0A, 0x2E, 0x13, 0x28, 0x2E, 0x05, 0x28,
    0x2E, 0x04, 0x28, 0xAD, 0x07, 0x28, 0xC9, 0x80, 0x10, 0x1F, 0xAD, 0x08,
    0x28, 0xC9, 0x1D, 0x10, 0x32, 0xAD, 0x0F, 0x28, 0x18, 0x69, 0x18, 0x8D,
    0x0F, 0x28, 0xC9, 0x79, 0x30, 0x25, 0xA9, 0x30, 0x8D, 0x0F, 0x28, 0xEE,
    0x08, 0x28, 0x4C, 0xB1, 0x32, 0xAD, 0x08, 0x28, 0xF0, 0x15, 0xAD, 0x0F,
    0x28, 0x38, 0xE9, 0x18, 0x8D, 0x0F, 0x28, 0xC9, 0x30, 0x10, 0x08, 0xA9,
    0x78, 0x8D, 0x0F, 0x28, 0xCE, 0x08, 0x28, 0xAD, 0x08, 0x28, 0x85, 0x70,
    0xAE, 0x0F, 0x28, 0xA9, 0x95, 0x85, 0x71, 0x4C, 0x1E, 0x32, 0xA2, 0x00,
    0xA0, 0x00, 0xBD, 0xD7, 0x28, 0xF0, 0x6B, 0x85, 0x71, 0xBD, 0xD6, 0x28,
    0x29, 0x1F, 0x85, 0x70, 0xB1, 0x70, 0x49, 0x81, 0xF0, 0x0F, 0xB1, 0x70,
    0x49, 0x3C, 0xF0, 0x09, 0xB1, 0x70, 0x49, 0x18, 0xF0, 0x03, 0x20, 0x08,
    0x30, 0xE6, 0x71, 0xA5, 0x71, 0xC9, 0x96, 0x30, 0x2A, 0xA9, 0x00, 0x9D,
    0xD7, 0x28, 0xAD, 0x02, 0xB0, 0x30, 0xFB, 0xA0, 0x80, 0xA9, 0x5C, 0x91,
    0x70, 0x20, 0x00, 0x30, 0xA9, 0xC5, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9,
    0xFF, 0x91, 0x70, 0xA0, 0x00, 0x88, 0x98, 0xD0, 0xFC, 0x20, 0x08, 0x30,
    0x4C, 0x34, 0x33, 0xA0, 0xC0, 0xB1, 0x70, 0x29, 0x24, 0xD0, 0x1A, 0xA5,
    0x71, 0x9D, 0xD7, 0x28, 0xBD, 0xD6, 0x28, 0x30, 0x06, 0x20, 0x1A, 0x30,
    0x4C, 0x34, 0x33, 0x20, 0x53, 0x30, 0xE8, 0xE8, 0xE0, 0x0A, 0xD0, 0x88,
    0x60, 0xA5, 0x71, 0xC9, 0x95, 0x10, 0x3D, 0xA0, 0x00, 0xB1, 0x70, 0xF0,
    0x2C, 0xC9, 0xFF, 0xD0, 0x2B, 0x20, 0x08, 0x30, 0xA0, 0x60, 0xA9, 0x33,
    0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0x33, 0x91, 0x70, 0x20, 0x00, 0x30,
    0xA9, 0xF3, 0x91, 0x70, 0x20, 0x00, 0x30, 0xA9, 0xFF, 0x91, 0x70, 0x20,
    0x00, 0x30, 0xA9, 0xFF, 0x91, 0x70, 0x4C, 0x76, 0x33, 0x20, 0x08, 0x30,
    0xA9, 0x00, 0x9D, 0xD7, 0x28, 0x4C, 0x34, 0x33, 0xA9, 0x00, 0x9D, 0xD7,
    0x28, 0x20, 0x08, 0x30, 0xAD, 0x02, 0xB0, 0x30, 0xFB, 0xA0, 0x80, 0xA9,
    0x42, 0x91, 0x70, 0xA0, 0xA0, 0xA9, 0x95, 0x91, 0x70, 0xA0, 0xC0, 0xA9,
    0x28, 0x91, 0x70, 0xA0, 0xE0, 0xA9, 0xC5, 0x91, 0x70, 0xA9, 0xFF, 0x8D,
    0x06, 0x28, 0x60, 0xAD, 0x0C, 0x28, 0xD0, 0x03, 0x4C, 0x48, 0x35, 0x85,
    0x71, 0xAD, 0x0B, 0x28, 0x85, 0x70, 0xC6, 0x71, 0xA5, 0x71, 0xC9, 0x80,
    0x30, 0x1C, 0xA0, 0xC0, 0xB1, 0x70, 0xD0, 0x21, 0x20, 0x38, 0x30, 0xE6,
    0x71, 0xA0, 0xA0, 0xB1, 0x70, 0xD0, 0x03, 0x20, 0x08, 0x30, 0xC6, 0x71,
    0xA5, 0x71, 0x8D, 0x0C, 0x28, 0x60, 0xE6, 0x71, 0x20, 0x08, 0x30, 0xA9,
    0x00, 0x8D, 0x0C, 0x28, 0x60, 0x20, 0x08, 0x30, 0xE6, 0x71, 0x20, 0x08,
    0x30, 0xA9, 0x00, 0x8D, 0x0C, 0x28, 0xC6, 0x71, 0xA5, 0x71, 0xC9, 0x82,
    0x10, 0x7F, 0xA0, 0x08, 0x20, 0x88, 0xC9, 0xC6, 0x04, 0xA5, 0x08, 0x8D,
    0x04, 0x28, 0xC9, 0xC8, 0x90, 0x07, 0xA9, 0xC8, 0xA2, 0x20, 0x4C, 0x22,
    0x34, 0xC9, 0x64, 0x90, 0x07, 0xA9, 0x64, 0xA2, 0x10, 0x4C, 0x22, 0x34,
    0xA9, 0x32, 0xA2, 0x00, 0x18, 0x6D, 0x01, 0x28, 0x8D, 0x01, 0x28, 0xA9,
    0x00, 0x6D, 0x02, 0x28, 0x8D, 0x02, 0x28, 0xC6, 0x70, 0xC6, 0x70, 0x20,
    0x08, 0x30, 0xE6, 0x70, 0x20, 0x08, 0x30, 0xE6, 0x70, 0xE6, 0x70, 0xE6,
    0x70, 0x20, 0x08, 0x30, 0xC6, 0x70, 0xC6, 0x70, 0xA0, 0x00, 0x2C, 0x02,
    0xB0, 0x30, 0xFB, 0xBD, 0x34, 0x3B, 0x91, 0x70, 0xE8, 0x20, 0x00, 0x30,
    0x90, 0xF5, 0x4C, 0x64, 0x3B, 0xE6, 0x70, 0x20, 0x08, 0x30, 0x18, 0xA9,
    0x64, 0x6D, 0x01, 0x28, 0x8D, 0x01, 0x28, 0xA9, 0x00, 0x6D, 0x02, 0x28,
    0x8D, 0x02, 0x28, 0xA9, 0x00, 0x8D, 0x00, 0x28, 0x60, 0xA2, 0x72, 0xA0,
    0x00, 0xBD, 0x01, 0x28, 0xF0, 0x10, 0x85, 0x71, 0xBD, 0x00, 0x28, 0x85,
    0x70, 0xB1, 0x70, 0xD0, 0x05, 0xA9, 0x1E, 0x4C, 0xF1, 0x34, 0xE8, 0xE8,
    0xE0, 0x86, 0xD0, 0xE5, 0xBD, 0x01, 0x28, 0xF0, 0x10, 0x85, 0x71, 0xBD,
    0x00, 0x28, 0x85, 0x70, 0xB1, 0x70, 0xD0, 0x05, 0xA9, 0x14, 0x4C, 0xF1,
    0x34, 0xE8, 0xE8, 0xE0, 0xAE, 0xD0, 0xE5, 0xBD, 0x01, 0x28, 0xF0, 0x10,
    0x85, 0x71, 0xBD, 0x00, 0x28, 0x85, 0x70, 0xB1, 0x70, 0xD0, 0x05, 0xA9,
    0x0A, 0x4C, 0xF1, 0x34, 0xE8, 0xE8, 0xE0, 0xD6, 0xD0, 0xE5, 0xA2, 0x00,
    0xBD, 0xD7, 0x28, 0xF0, 0x13, 0x85, 0x71, 0xBD, 0xD6, 0x28, 0x29, 0x1F,
    0x85, 0x70, 0xB1, 0x70, 0xD0, 0x06, 0xA9, 0x00, 0x9D, 0xD7, 0x28, 0x60,
    0xE8, 0xE8, 0xE0, 0x0A, 0xD0, 0xE2, 0x60, 0x18, 0x6D, 0x01, 0x28, 0x8D,
    0x01, 0x28, 0xA9, 0x00, 0x6D, 0x02, 0x28, 0x8D, 0x02, 0x28, 0xAD, 0x02,
    0xB0, 0x30, 0xFB, 0xA0, 0x00, 0xA9, 0x18, 0x91, 0x70, 0xA0, 0x20, 0xA9,
    0x44, 0x91, 0x70, 0xA0, 0x40, 0xA9, 0x92, 0x91, 0x70, 0xA0, 0x60, 0xA9,
    0x22, 0x91, 0x70, 0xA0, 0x80, 0xA9, 0x40, 0x91, 0x70, 0xA0, 0xA0, 0xA9,
    0x10, 0x91, 0x70, 0xCE, 0x03, 0x28, 0xA9, 0x00, 0x9D, 0x01, 0x28, 0xA0,
    0x63, 0x88, 0x98, 0xAA, 0xCA, 0x8A, 0xD0, 0xFC, 0xAD, 0x02, 0xB0, 0x49,
    0x04, 0x8D, 0x02, 0xB0, 0x98, 0xD0, 0xEE, 0x4C, 0x08, 0x30, 0x2C, 0x02,
    0xB0, 0x50, 0x01, 0x60, 0xA9, 0x94, 0x8D, 0x0C, 0x28, 0xAD, 0x08, 0x28,
    0x8D, 0x0B, 0x28, 0xEE, 0x0B, 0x28, 0xA9, 0x95, 0x85, 0x71, 0xAD, 0x0B,
    0x28, 0x85, 0x70, 0xA0, 0x00, 0xB1, 0x70, 0x8D, 0x10, 0x28, 0xAD, 0x02,
    0xB0, 0x49, 0x04, 0x8D, 0x02, 0xB0, 0x60, 0x2C, 0x00, 0x28, 0x50, 0x3F,
    0x20, 0xA9, 0x33, 0x20, 0x4C, 0x32, 0xA9, 0x81, 0x85, 0x71, 0xAD, 0x00,
    0x28, 0x30, 0x11, 0x29, 0x1F, 0x85, 0x70, 0xA2, 0x18, 0x20, 0x1E, 0x32,
    0xA9, 0xC0, 0x05, 0x70, 0x8D, 0x00, 0x28, 0x60, 0xAD, 0x00, 0x28, 0x29,
    0x1F, 0x85, 0x70, 0x20, 0x08, 0x30, 0xE6, 0x70, 0xA5, 0x70, 0xC9, 0x1E,
    0x10, 0x26, 0xA2, 0x00, 0x20, 0x1E, 0x32, 0xA9, 0x40, 0x05, 0x70, 0x8D,
    0x00, 0x28, 0x60, 0xAD, 0x04, 0x28, 0x29, 0xFB, 0xF0, 0x01, 0x60, 0xA9,
    0x40, 0x8D, 0x00, 0x28, 0xAD, 0x03, 0x28, 0xF0, 0x01, 0x60, 0xA9, 0x00,
    0x8D, 0x00, 0x28, 0x60, 0xA9, 0x00, 0x8D, 0x00, 0x28, 0x20, 0x08, 0x30,
    0xE6, 0x70, 0x20, 0x08, 0x30, 0xE6, 0x70, 0x4C, 0x08, 0x30, 0xA2, 0x72,
    0x18, 0xBD, 0x01, 0x28, 0xD0, 0x03, 0x4C, 0x73, 0x36, 0x85, 0x71, 0xAD,
    0x00, 0x28, 0xF0, 0x0D, 0xA0, 0x14, 0xAD, 0x02, 0xB0, 0x49, 0x04, 0x8D,
    0x02, 0xB0, 0x88, 0xD0, 0xF5, 0xBD, 0x00, 0x28, 0x85, 0x70, 0x20, 0x08,
    0x30, 0xA5, 0x70, 0x6D, 0x09, 0x28, 0x9D, 0x00, 0x28, 0x18, 0xD0, 0x0C,
    0xAD, 0x09, 0x28, 0xC9, 0xFF, 0xD0, 0x05, 0xA9, 0x01, 0x8D, 0x0A, 0x28,
    0xBD, 0x00, 0x28, 0xC9, 0x1F, 0xD0, 0x0C, 0xAD, 0x09, 0x28, 0xC9, 0x01,
    0xD0, 0x05, 0xA9, 0xFF, 0x8D, 0x0A, 0x28, 0xBD, 0x00, 0x28, 0x85, 0x70,
    0x29, 0x01, 0xF0, 0x06, 0x20, 0x83, 0x30, 0x4C, 0x47, 0x36, 0x20, 0x46,
    0x31, 0x8A, 0x48, 0xA2, 0x00, 0xE8, 0xAC, 0x03, 0x28, 0x88, 0x98, 0xD0,
    0xFC, 0xE0, 0xC8, 0xD0, 0xF4, 0x20, 0xA9, 0x33, 0x20, 0x4C, 0x32, 0x20,
    0xA9, 0x33, 0x20, 0x4C, 0x32, 0x68, 0xAA, 0x29, 0x03, 0xD0, 0x0A, 0x8A,
    0x48, 0x20, 0xC0, 0x32, 0x20, 0x75, 0x35, 0x68, 0xAA, 0xE8, 0xE8, 0xE0,
    0x86, 0xF0, 0x03, 0x4C, 0xE6, 0x35, 0x18, 0x60, 0xA2, 0x86, 0x18, 0xBD,
    0x01, 0x28, 0xD0, 0x03, 0x4C, 0x0D, 0x37, 0x85, 0x71, 0xAD, 0x00, 0x28,
    0xF0, 0x0D, 0xA0, 0x14, 0xAD, 0x02, 0xB0, 0x49, 0x04, 0x8D, 0x02, 0xB0,
    0x88, 0xD0, 0xF5, 0xBD, 0x00, 0x28, 0x85, 0x70, 0x20, 0x08, 0x30, 0xA5,
    0x70, 0x6D, 0x09, 0x28, 0x9D, 0x00, 0x28, 0x18, 0xD0, 0x0C, 0xAD, 0x09,
    0x28, 0xC9, 0xFF, 0xD0, 0x05, 0xA9, 0x01, 0x8D, 0x0A, 0x28, 0xBD, 0x00,
    0x28, 0xC9, 0x1F, 0xD0, 0x0C, 0xAD, 0x09, 0x28, 0xC9, 0x01, 0xD0, 0x05,
    0xA9, 0xFF, 0x8D, 0x0A, 0x28, 0xBD, 0x00, 0x28, 0x85, 0x70, 0x29, 0x01,
    0xF0, 0x06, 0x20, 0xC4, 0x30, 0x4C, 0xE1, 0x36, 0x20, 0x87, 0x31, 0x8A,
    0x48, 0xA2, 0x00, 0xE8, 0xAC, 0x03, 0x28, 0x88, 0x98, 0xD0, 0xFC, 0xE0,
    0xC8, 0xD0, 0xF4, 0x20, 0xA9, 0x33, 0x20, 0x4C, 0x32, 0x20, 0xA9, 0x33,
    0x20, 0x4C, 0x32, 0x68, 0xAA, 0x29, 0x03, 0xD0, 0x0A, 0x8A, 0x48, 0x20,
    0xC0, 0x32, 0x20, 0x75, 0x35, 0x68, 0xAA, 0xE8, 0xE8, 0xE0, 0x9A, 0xF0,
    0x03, 0x4C, 0x80, 0x36, 0x18, 0x60, 0xA2, 0x9A, 0x18, 0xBD, 0x01, 0x28,
    0xD0, 0x03, 0x4C, 0xA7, 0x37, 0x85, 0x71, 0xAD, 0x00, 0x28, 0xF0, 0x0D,
    0xA0, 0x14, 0xAD, 0x02, 0xB0, 0x49, 0x04, 0x8D, 0x02, 0xB0, 0x88, 0xD0,
    0xF5, 0xBD, 0x00, 0x28, 0x85, 0x70, 0x20, 0x08, 0x30, 0xA5, 0x70, 0x6D,
    0x09, 0x28, 0x9D, 0x00, 0x28, 0x18, 0xD0, 0x0C, 0xAD, 0x09, 0x28, 0xC9,
    0xFF, 0xD0, 0x05, 0xA9, 0x01, 0x8D, 0x0A, 0x28, 0xBD, 0x00, 0x28, 0xC9,
    0x1F, 0xD0, 0x0C, 0xAD, 0x09, 0x28, 0xC9, 0x01, 0xD0, 0x05, 0xA9, 0xFF,
    0x8D, 0x0A, 0x28, 0xBD, 0x00, 0x28, 0x85, 0x70, 0x29, 0x01, 0xF0, 0x06,
    0x20, 0xC4, 0x30, 0x4C, 0x7B, 0x37, 0x20, 0x87, 0x31, 0x8A, 0x48, 0xA2,
    0x00, 0xE8, 0xAC, 0x03, 0x28, 0x88, 0x98, 0xD0, 0xFC, 0xE0, 0xC8, 0xD0,
    0xF4, 0x20, 0xA9, 0x33, 0x20, 0x4C, 0x32, 0x20, 0xA9, 0x33, 0x20, 0x4C,
    0x32, 0x68, 0xAA, 0x29, 0x03, 0xD0, 0x0A, 0x8A, 0x48, 0x20, 0xC0, 0x32,
    0x20, 0x75, 0x35, 0x68, 0xAA, 0xE8, 0xE8, 0xE0, 0xAE, 0xF0, 0x03, 0x4C,
    0x1A, 0x37, 0x18, 0x60, 0xA2, 0xAE, 0x18, 0xBD, 0x01, 0x28, 0xD0, 0x03,
    0x4C, 0x41, 0x38, 0x85, 0x71, 0xAD, 0x00, 0x28, 0xF0, 0x0D, 0xA0, 0x14,
    0xAD, 0x02, 0xB0, 0x49, 0x04, 0x8D, 0x02, 0xB0, 0x88, 0xD0, 0xF5, 0xBD,
    0x00, 0x28, 0x85, 0x70, 0x20, 0x08, 0x30, 0xA5, 0x70, 0x6D, 0x09, 0x28,
    0x9D, 0x00, 0x28, 0x18, 0xD0, 0x0C, 0xAD, 0x09, 0x28, 0xC9, 0xFF, 0xD0,
    0x05, 0xA9, 0x01, 0x8D, 0x0A, 0x28, 0xBD, 0x00, 0x28, 0xC9, 0x1F, 0xD0,
    0x0C, 0xAD, 0x09, 0x28, 0xC9, 0x01, 0xD0, 0x05, 0xA9, 0xFF, 0x8D, 0x0A,
    0x28, 0xBD, 0x00, 0x28, 0x85, 0x70, 0x29, 0x01, 0xF0, 0x06, 0x20, 0x05,
    0x31, 0x4C, 0x15, 0x38, 0x20, 0xC8, 0x31, 0x8A, 0x48, 0xA2, 0x00, 0xE8,
    0xAC, 0x03, 0x28, 0x88, 0x98, 0xD0, 0xFC, 0xE0, 0xC8, 0xD0, 0xF4, 0x20,
    0xA9, 0x33, 0x20, 0x4C, 0x32, 0x20, 0xA9, 0x33, 0x20, 0x4C, 0x32, 0x68,
    0xAA, 0x29, 0x03, 0xD0, 0x0A, 0x8A, 0x48, 0x20, 0xC0, 0x32, 0x20, 0x75,
    0x35, 0x68, 0xAA, 0xE8, 0xE8, 0xE0, 0xC2, 0xF0, 0x03, 0x4C, 0xB4, 0x37,
    0x18, 0x60, 0xA2, 0xC2, 0x18, 0xBD, 0x01, 0x28, 0xD0, 0x03, 0x4C, 0xDB,
    0x38, 0x85, 0x71, 0xAD, 0x00, 0x28, 0xF0, 0x0D, 0xA0, 0x14, 0xAD, 0x02,
    0xB0, 0x49, 0x04, 0x8D, 0x02, 0xB0, 0x88, 0xD0, 0xF5, 0xBD, 0x00, 0x28,
    0x85, 0x70, 0x20, 0x08, 0x30, 0xA5, 0x70, 0x6D, 0x09, 0x28, 0x9D, 0x00,
    0x28, 0x18, 0xD0, 0x0C, 0xAD, 0x09, 0x28, 0xC9, 0xFF, 0xD0, 0x05, 0xA9,
    0x01, 0x8D, 0x0A, 0x28, 0xBD, 0x00, 0x28, 0xC9, 0x1F, 0xD0, 0x0C, 0xAD,
    0x09, 0x28, 0xC9, 0x01, 0xD0, 0x05, 0xA9, 0xFF, 0x8D, 0x0A, 0x28, 0xBD,
    0x00, 0x28, 0x85, 0x70, 0x29, 0x01, 0xF0, 0x06, 0x20, 0x05, 0x31, 0x4C,
    0xAF, 0x38, 0x20, 0xC8, 0x31, 0x8A, 0x48, 0xA2, 0x00, 0xE8, 0xAC, 0x03,
    0x28, 0x88, 0x98, 0xD0, 0xFC, 0xE0, 0xC8, 0xD0, 0xF4, 0x20, 0xA9, 0x33,
    0x20, 0x4C, 0x32, 0x20, 0xA9, 0x33, 0x20, 0x4C, 0x32, 0x68, 0xAA, 0x29,
    0x03, 0xD0, 0x0A, 0x8A, 0x48, 0x20, 0xC0, 0x32, 0x20, 0x75, 0x35, 0x68,
    0xAA, 0xE8, 0xE8, 0xE0, 0xD6, 0xF0, 0x03, 0x4C, 0x4E, 0x38, 0x18, 0x60,
    0xA2, 0x72, 0x18, 0xBD, 0x01, 0x28, 0xF0, 0x23, 0x85, 0x71, 0xBD, 0x00,
    0x28, 0x85, 0x70, 0x20, 0x08, 0x30, 0xA5, 0x71, 0x69, 0x01, 0x9D, 0x01,
    0x28, 0x18, 0x85, 0x71, 0xA5, 0x70, 0x29, 0x01, 0xF0, 0x06, 0x20, 0x83,
    0x30, 0x4C, 0x11, 0x39, 0x20, 0x46, 0x31, 0xE8, 0xE8, 0xE0, 0x86, 0xD0,
    0xD1, 0x18, 0x60, 0xA2, 0x86, 0x18, 0xBD, 0x01, 0x28, 0xF0, 0x23, 0x85,
    0x71, 0xBD, 0x00, 0x28, 0x85, 0x70, 0x20, 0x08, 0x30, 0xA5, 0x71, 0x69,
    0x01, 0x9D, 0x01, 0x28, 0x18, 0x85, 0x71, 0xA5, 0x70, 0x29, 0x01, 0xF0,
    0x06, 0x20, 0xC4, 0x30, 0x4C, 0x44, 0x39, 0x20, 0x87, 0x31, 0xE8, 0xE8,
    0xE0, 0xAE, 0xD0, 0xD1, 0x18, 0x60, 0xA2, 0xAE, 0x18, 0xBD, 0x01, 0x28,
    0xF0, 0x23, 0x85, 0x71, 0xBD, 0x00, 0x28, 0x85, 0x70, 0x20, 0x08, 0x30,
    0xA5, 0x71, 0x69, 0x01, 0x9D, 0x01, 0x28, 0x18, 0x85, 0x71, 0xA5, 0x70,
    0x29, 0x01, 0xF0, 0x06, 0x20, 0x05, 0x31, 0x4C, 0x77, 0x39, 0x20, 0xC8,
    0x31, 0xE8, 0xE8, 0xE0, 0xD6, 0xD0, 0xD1, 0x18, 0x60, 0xA0, 0x72, 0xAD,
    0x03, 0x28, 0xC9, 0x0F, 0x10, 0x02, 0x0A, 0x0A, 0x8D, 0x12, 0x28, 0xAD,
    0x04, 0x28, 0x29, 0x48, 0x69, 0x38, 0x0A, 0x0A, 0x2E, 0x13, 0x28, 0x2E,
    0x05, 0x28, 0x2E, 0x04, 0x28, 0xAD, 0x04, 0x28, 0x29, 0x07, 0xD0, 0x2C,
    0xA9, 0x28, 0x85, 0x71, 0xA9, 0x51, 0x85, 0x70, 0xB1, 0x70, 0xD0, 0x27,
    0xA9, 0x3D, 0x85, 0x70, 0xB1, 0x70, 0xD0, 0x1F, 0xA9, 0x29, 0x85, 0x70,
    0xB1, 0x70, 0xD0, 0x17, 0xA9, 0x15, 0x85, 0x70, 0xB1, 0x70, 0xD0, 0x0F,
    0xA9, 0x01, 0x85, 0x70, 0xB1, 0x70, 0xD0, 0x07, 0xC8, 0xC8, 0xC0, 0x86,
    0xD0, 0xB5, 0x60, 0xA2, 0x00, 0xBD, 0xD7, 0x28, 0xD0, 0x18, 0xB1, 0x70,
    0x18, 0x69, 0x01, 0x9D, 0xD7, 0x28, 0xC6, 0x70, 0xAD, 0x04, 0x28, 0x29,
    0x80, 0x18, 0x71, 0x70, 0x9D, 0xD6, 0x28, 0x4C, 0xD2, 0x39, 0xE8, 0xE8,
    0xE0, 0x0A, 0xD0, 0x03, 0x4C, 0xD2, 0x39, 0xEC, 0x12, 0x28, 0x30, 0xD5,
    0x4C, 0xD2, 0x39, 0xA2, 0x72, 0xBD, 0x01, 0x28, 0x85, 0x71, 0xBD, 0x00,
    0x28, 0x85, 0x70, 0x20, 0x83, 0x30, 0xE8, 0xE8, 0xE0, 0x86, 0xD0, 0xED,
    0xBD, 0x01, 0x28, 0x85, 0x71, 0xBD, 0x00, 0x28, 0x85, 0x70, 0x20, 0xC4,
    0x30, 0xE8, 0xE8, 0xE0, 0xAE, 0xD0, 0xED, 0xBD, 0x01, 0x28, 0x85, 0x71,
    0xBD, 0x00, 0x28, 0x85, 0x70, 0x20, 0x05, 0x31, 0xE8, 0xE8, 0xE0, 0xD6,
    0xD0, 0xED, 0x60, 0x20, 0xE4, 0x35, 0x20, 0x7F, 0x39, 0xA9, 0x00, 0x8D,
    0x0E, 0x28, 0xAD, 0x06, 0x28, 0xF0, 0x01, 0x60, 0x20, 0x7E, 0x36, 0x20,
    0x7F, 0x39, 0xA9, 0x01, 0x8D, 0x0E, 0x28, 0xAD, 0x06, 0x28, 0xF0, 0x01,
    0x60, 0x20, 0x18, 0x37, 0x20, 0x7F, 0x39, 0xA9, 0x02, 0x8D, 0x0E, 0x28,
    0xAD, 0x06, 0x28, 0xF0, 0x01, 0x60, 0x20, 0xB2, 0x37, 0x20, 0x7F, 0x39,
    0xA9, 0x03, 0x8D, 0x0E, 0x28, 0xAD, 0x06, 0x28, 0xF0, 0x01, 0x60, 0x20,
    0x4C, 0x38, 0x20, 0x7F, 0x39, 0xA9, 0x04, 0x8D, 0x0E, 0x28, 0xAD, 0x06,
    0x28, 0xF0, 0x01, 0x60, 0x20, 0x75, 0x35, 0x20, 0xC0, 0x32, 0x20, 0x7F,
    0x39, 0x20, 0x4C, 0x32, 0x20, 0xA9, 0x33, 0xA2, 0x00, 0x8A, 0x1D, 0xD7,
    0x28, 0xE8, 0xE8, 0xE0, 0x0A, 0xD0, 0xF7, 0x0D, 0x00, 0x28, 0x0D, 0x03,
    0x28, 0xD0, 0x01, 0x60, 0xAD, 0x03, 0x28, 0xD0, 0x0D, 0xA2, 0x00, 0xA0,
    0xDC, 0xC8, 0xD0, 0xFD, 0xE8, 0xD0, 0xF8, 0x4C, 0xF4, 0x3A, 0xAD, 0x11,
    0x28, 0xA8, 0x49, 0x10, 0x8D, 0x11, 0x28, 0x98, 0xA2, 0x05, 0x88, 0xEA,
    0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xD0, 0xF5, 0xA8, 0xAD, 0x02,
    0xB0, 0x49, 0x04, 0x8D, 0x02, 0xB0, 0x98, 0xCA, 0xD0, 0xE8, 0xAD, 0x00,
    0x28, 0xF0, 0x0D, 0xA0, 0x14, 0xAD, 0x02, 0xB0, 0x49, 0x04, 0x8D, 0x02,
    0xB0, 0x88, 0xD0, 0xF5, 0xAD, 0x0A, 0x28, 0xD0, 0x03, 0x4C, 0x45, 0x3A,
    0x20, 0x4C, 0x32, 0x20, 0xE6, 0x38, 0x20, 0x19, 0x39, 0x20, 0x4C, 0x39,
    0xA5, 0x71, 0xC9, 0x95, 0x30, 0x06, 0xA9, 0x01, 0x8D, 0x0D, 0x28, 0x60,
    0xAD, 0x0A, 0x28, 0x8D, 0x09, 0x28, 0xA9, 0x00, 0x8D, 0x0A, 0x28, 0x4C,
    0x45, 0x3A, 0x00, 0x7B, 0x42, 0x7A, 0x0A, 0x7B, 0x00, 0x00, 0x00, 0xC0,
    0x40, 0x40, 0x40, 0xC0, 0x00, 0x00, 0x00, 0x13, 0x32, 0x12, 0x12, 0x3B,
    0x00, 0x00, 0x00, 0xDE, 0x52, 0x52, 0x52, 0xDE, 0x00, 0x00, 0x00, 0x7B,
    0x0A, 0x7A, 0x42, 0x7B, 0x00, 0x00, 0x00, 0xDE, 0x52, 0x52, 0x52, 0xDE,
    0x00, 0x00, 0xE6, 0x70, 0xBD, 0x34, 0x3B, 0x91, 0x70, 0xE8, 0x20, 0x00,
    0x30, 0x90, 0xF5, 0xA9, 0x00, 0x8D, 0x00, 0x28, 0xA2, 0x00, 0xBD, 0x00,
    0x30, 0x29, 0x04, 0x4D, 0x02, 0xB0, 0x8D, 0x02, 0xB0, 0xA0, 0x00, 0x88,
    0xD0, 0xFD, 0xE8, 0xD0, 0xED, 0x20, 0x08, 0x30, 0xC6, 0x70, 0x4C, 0x08,
    0x30, 0x60, 0xA0, 0x08, 0x20, 0x88, 0xC9, 0xC6, 0x04, 0xA5, 0x08, 0x29,
    0x3F, 0xD0, 0x53, 0x2E, 0x61, 0x3B, 0x50, 0x2E, 0x27, 0x22, 0x41, 0x54,
    0x54, 0x45, 0x4D, 0x50, 0x54, 0x20, 0x54, 0x4F, 0x20, 0x4C, 0x45, 0x41,
    0x56, 0x45, 0x20, 0x47, 0x41, 0x4C, 0x41, 0x58, 0x59, 0x22, 0x0D, 0x27,
    0x4C, 0x6A, 0x46, 0x4F, 0x52, 0x40, 0x3D, 0x30, 0x54, 0x4F, 0x33, 0x30,
    0x30, 0x30, 0x3B, 0x4E, 0x2E, 0x3B, 0x52, 0x2E, 0x0D, 0x00, 0x20, 0x20,
    0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
    0x20, 0x20, 0x20, 0x39, 0x38, 0x30, 0x0D, 0xE2, 0x20, 0x90, 0x12, 0x00,
    0x20, 0xC0, 0x30, 0xB0, 0x00, 0x62, 0x00, 0x00, 0x50, 0x50, 0x40, 0x82,
    0x22, 0x00};
#endif

void HandleWifiConfigWrite(u8 val)
{
  // Bestandspaden (pas aan naar "SD:/..." als je drive prefixes gebruikt)
  const char *pTargetFile = "/wpa_supplicant.conf";
  const char *pSourceFile = "/wpa_supplicant.con";

  if (val == 0x00)
  {
    // Verwijder wpa_supplicant.conf
    FRESULT res = f_unlink(pTargetFile);
    if (res == FR_OK)
    {
      // Bestand succesvol verwijderd
    }
    else if (res == FR_NO_FILE)
    {
      // Bestand bestond al niet
    }
  }
  else if (val == 0x2A)
  {
    // Kopieer wpa_supplicant.con naar wpa_supplicant.conf
    FIL fSrc, fDst;
    FRESULT resSrc = f_open(&fSrc, pSourceFile, FA_READ);
    if (resSrc != FR_OK)
    {
      return; // Bronbestand niet gevonden
    }

    FRESULT resDst = f_open(&fDst, pTargetFile, FA_CREATE_ALWAYS | FA_WRITE);
    if (resDst != FR_OK)
    {
      f_close(&fSrc);
      return;
    }

    // Buffer voor het kopiëren
    u8 buffer[512];
    UINT bytesRead = 0;
    UINT bytesWritten = 0;

    while (f_read(&fSrc, buffer, sizeof(buffer), &bytesRead) == FR_OK && bytesRead > 0)
    {
      if (f_write(&fDst, buffer, bytesRead, &bytesWritten) != FR_OK || bytesWritten < bytesRead)
      {
        break; // Schrijffout
      }
    }

    f_sync(&fDst);
    f_close(&fDst);
    f_close(&fSrc);
  }
}
// --- Bare-metal Stubs voor POSIX File I/O ---
// If standard FILE is available (included via stdio.h), do not redefine it.
// Provide minimal inline stubs for environments where fopen/fread/fclose are
// unavailable at link time. These declarations rely on FILE being defined by
// the system headers included above.

inline FILE *fopen(const char *filename, const char *mode)
{
  (void)filename;
  (void)mode;
  return nullptr;
}

inline size_t fread(void *ptr, size_t size, size_t nmemb, FILE *stream)
{
  (void)ptr;
  (void)size;
  (void)nmemb;
  (void)stream;
  return 0;
}

inline int fclose(FILE *stream)
{
  (void)stream;
  return 0;
}
// --------------------------------------------
static uint8_t g_SharedAtomPages[1024] __attribute__((aligned(256)));

// Allow external GPIO sync to push sampled data into VIA
void CAtomEmulator::SetViaPortBInputs(uint8_t inputs)
{
  m_Via.SetPortBInputs(inputs);
}

// Forward GPIO helper prototypes (defined only if USE_HW_GPIO is enabled)
// Manually control hardware GPIO usage here. Edit the value below to 1 to
// enable real GPIO access, or 0 to use full emulation.

#if USE_HW_GPIO

#endif

// Constructor met exact matchende declaratievolgorde uit atomemulator.h
CAtomEmulator::CAtomEmulator()
    : m_nCoreId(0),
      m_bInitialized(false),
      m_bTurbo(false),
      m_bPAL(ATOM_PAL_TIMING != 0),
      m_pKernel(nullptr),
      m_pConsole(nullptr),
      m_pRam(nullptr),
      m_pRom(nullptr),
      m_pUtilityPtr(nullptr),
      m_pABasicPtr(nullptr),
      m_pAFloatPtr(nullptr),
      m_pDosRomPtr(nullptr),
      m_pAKernelPtr(nullptr),
      m_a(0), m_x(0), m_y(0), m_s(0xFF), m_pc(0x0000),
      m_skipint(0), m_nmi(0), m_nmilock(0), m_interrupt(0), m_timetolive(0), m_oldnmi(0),
      m_fskipcount(0), m_skipint2(0), m_oldnmi2(0),
      m_tapeon(0), m_totcyc(0), m_tapecyc(635),
      m_cycles(0), m_output(0), m_ins(0), m_lns(0),
      m_RR_bankreg(0), m_RR_enables(0), m_RR_jumpers(0),
      m_ramrom_enable(1), m_main_ramflag(5),
      m_nGfxMode(0), m_nCss(0), m_nPaletteTraceFrame(0),
      m_nLastIrqTraceFrame(0xFFFFFFF8),
      m_nLastCssWriteTraceFrame(0xFFFFFFF8), m_nLastCssRasterTraceFrame(0xFFFFFFF8),
      m_nLastRasterCss(0), m_nRtcIndex(0),
      m_debugon(1), m_snow(0), m_vid_top(0xA000), m_sndatomsid(0),
      m_bVRAMChanged(true), m_bFullRedrawNeeded(true)
{
  memset(&m_p, 0, sizeof(m_p));
  memset(m_fetcheddat, 0, sizeof(m_fetcheddat));
  memset(m_fetchc, 0, sizeof(m_fetchc));
  memset(m_readc, 0, sizeof(m_readc));
  memset(m_writec, 0, sizeof(m_writec));
  memset(m_LastTextVRAM, 0xFF, sizeof(m_LastTextVRAM));
}

CAtomEmulator::~CAtomEmulator()
{
  if (m_pRam != nullptr)
  {
    delete[] m_pRam;
    m_pRam = nullptr;
  }
  if (m_pRom != nullptr)
  {
    delete[] m_pRom;
    m_pRom = nullptr;
  }
}

void CAtomEmulator::InitKeymap()
{
  for (int c = 0; c < 128; c++)
  {
    m_aKeyLookup[c] = static_cast<uint8_t>(c);
    m_aKeyState[c] = 0;
  }
}

void CAtomEmulator::ClearKeyboard()
{
  m_Pia.ClearKeyboard();
}

static uint32_t s_nRandomSeed = 0x12345678;

static inline uint8_t BareMetalRand8(void)
{
  s_nRandomSeed = s_nRandomSeed * 1103515245 + 12345;
  return (uint8_t)(s_nRandomSeed >> 16);
}

bool CAtomEmulator::LoadROM(const char *pPath, int Size, int Offset)
{
  FIL File;
  char fullPath[256];

  if (strncmp(pPath, "SD:", 3) != 0)
  {
    strcpy(fullPath, "SD:");
    if (pPath[0] != '/')
    {
      strcat(fullPath, "/");
    }
    strcat(fullPath, pPath);
  }
  else
  {
    strcpy(fullPath, pPath);
  }

  FRESULT res = f_open(&File, fullPath, FA_READ | FA_OPEN_EXISTING);
  if (res != FR_OK)
  {
    CLogger::Get()->Write("LoadROM", LogError, "Cannot open ROM '%s' (FatFs=%d)", fullPath, (int)res);
    return false;
  }
  else
  {
    CLogger::Get()->Write("LoadROM", LogError, "Can open ROM '%s' (FatFs=%d)", fullPath, (int)res);
  }

  UINT bytesRead = 0;
  res = f_read(&File, &m_pRom[Offset], Size, &bytesRead);
  f_close(&File);
  if (res != FR_OK || bytesRead != (UINT)Size)
  {
    CLogger::Get()->Write("LoadROM", LogError, "Short/error reading ROM '%s' (%u/%d bytes)",
                          fullPath, (unsigned)bytesRead, Size);
    return false;
  }

  return true;
}

void CAtomEmulator::InitMem()
{
  if (!m_pRam)
  {
    m_pRam = new uint8_t[0x10000];
  }
  if (!m_pRom)
  {
    m_pRom = new uint8_t[ROM_MEM_SIZE + RAM_ROM_SIZE];
  }

  memset(m_pRam, 0x00, 0x10000);
  memset(m_pRom, 0, ROM_MEM_SIZE + RAM_ROM_SIZE);

  m_pRam[8] = BareMetalRand8();
  m_pRam[9] = BareMetalRand8();
  m_pRam[10] = BareMetalRand8();
  m_pRam[11] = BareMetalRand8();

  // Vul de tekst-schaduwbuffer met 0xFF zodat 0x00 in VRAM altijd als dirty wordt gezien
  memset(m_LastTextVRAM, 0xFF, sizeof(m_LastTextVRAM));
  m_bFullRedrawNeeded = true;
  m_bVRAMChanged = true;
}

bool CAtomEmulator::LoadROMs()
{
  bool ok = true;
  ok &= LoadROM("roms/akernel.rom", ROM_SIZE_ATOM, ROM_OFS_AKERNEL);
  ok &= LoadROM("roms/dosrom.rom", ROM_SIZE_ATOM, ROM_OFS_DOSROM);
  ok &= LoadROM("roms/afloat.rom", ROM_SIZE_ATOM, ROM_OFS_AFLOAT);
  ok &= LoadROM("roms/abasic.rom", ROM_SIZE_ATOM, ROM_OFS_ABASIC);
  ok &= LoadROM("roms/axr1.rom", ROM_SIZE_ATOM, ROM_OFS_UTILITY);
  ok &= LoadROM("roms/ramrom_b5.rom", RAM_ROM_SIZE, ROM_OFS_RAMROM);
  /*
  Geheugenadres:   Hex-dump:     Assembler-instructie:
$FF73            A9 0A         LDA #$0A       ; Laad waarde #0A (LineFeed)
$FF75
  #0000–#3FFF / #4000–#7FFF: RAM-uitbreidingen / Floating Point BASIC (#5000)

#A000: Extension ROM (zoals de AXR1 / Utilities)

#E000 (Slot 7 / DOS-ruimte): Hier heeft Tom Walker de AtoMMC DOS ROM van Charlie Robson geplaatst in plaats van de floppy-DOS.

#F000: Atom OS / Kernel
  */
#ifdef debugger
  memcpy(&m_pRam[0x2900], Invader + 0X16, sizeof(Invader) - 0x16);
#endif
  return ok;
}

void CAtomEmulator::SetDosRomPtr()
{
  if (m_pRom != nullptr)
  {
    m_pDosRomPtr = &m_pRom[ROM_OFS_DOSROM];
    // CLogger::Get()->Write("emulator", LogNotice, "setdosrom pointer gedoe");
  }
}

void CAtomEmulator::SetRRPtrs(void)
{
  if (m_pRom == nullptr)
    return;

  if (m_ramrom_enable)
  {
    // --- ATOM MODE LOGICA ---
    if (RR_bit_set(RAMROM_FLAG_DISKROM))
    {
      // Atom Mode met DISKROM = 1
      m_pABasicPtr = &m_pRom[ROM_OFS_RR_ABASIC1];
      m_pAFloatPtr = &m_pRom[ROM_OFS_RR_AFLOAT1];
      m_pDosRomPtr = &m_pRom[ROM_OFS_RR_DOSROM1];
      m_pAKernelPtr = &m_pRom[ROM_OFS_RR_AKERNEL1];
    }
    else
    {
      // Atom Mode met DISKROM = 0
      m_pABasicPtr = &m_pRom[ROM_OFS_RR_ABASIC0];
      m_pAFloatPtr = &m_pRom[ROM_OFS_RR_AFLOAT0];
      m_pAKernelPtr = &m_pRom[ROM_OFS_RR_AKERNEL0];
      SetDosRomPtr();
    }

    // --- UTILITY BLOCK MAPPING ($A000) ---
    if ((m_RR_enables & RAMROM_FLAG_EXTRAM) && (m_RR_bankreg == 0))
    {
      m_pUtilityPtr = &m_pRam[0x7000];
    }
    else
    {
      m_pUtilityPtr = &m_pRom[ROM_OFS_RR_UTILITY + (m_RR_bankreg * ROM_SIZE_ATOM)];
    }
  }
  else
  {
    // --- STANDAARD MODUS (Geen RAMROM board) ---
    m_pUtilityPtr = &m_pRom[ROM_OFS_UTILITY];
    m_pABasicPtr = &m_pRom[ROM_OFS_ABASIC];
    m_pAFloatPtr = &m_pRom[ROM_OFS_AFLOAT];
    m_pAKernelPtr = &m_pRom[ROM_OFS_AKERNEL];
    SetDosRomPtr();
  }
}

void CAtomEmulator::ResetROM()
{
  SetRRPtrs();
}

bool CAtomEmulator::Initialize(unsigned nCoreId)
{
  m_nCoreId = nCoreId;
#ifdef debugger
  m_Debugger.SetEmulator(this);
  m_Debugger.SetDebug(false);
#endif
  if (nCoreId > 0)
  {
    CTimer::Get()->SimpleMsDelay(nCoreId * 50);
  }
  CLogger::Get()->Write("emulator", LogNotice, "Core %u: Initialize() start", nCoreId);

  InitKeymap();
  CLogger::Get()->Write("emulator", LogDebug, "Core %u: InitKeymap completed", nCoreId);
  InitMem();
  CLogger::Get()->Write("emulator", LogDebug, "Core %u: InitMem completed", nCoreId);

#if USE_HW_GPIO
  if (nCoreId == 0)
  {
    CLogger::Get()->Write("emulator", LogNotice, "Core %u: Initializing GPIO pins", nCoreId);
    GpioInitPins();
    CLogger::Get()->Write("emulator", LogNotice, "Core %u: GPIO init done", nCoreId);
  }
#endif

  CLogger::Get()->Write("emulator", LogDebug, "Core %u: Loading ROMs...", nCoreId);
  if (!LoadROMs())
  {
    CLogger::Get()->Write("emulator", LogError, "Core %u: ROM set incomplete", nCoreId);
    return false;
  }
  CLogger::Get()->Write("emulator", LogNotice, "Core %u: ROMs loaded successfully", nCoreId);

  m_ramrom_enable = true;
  m_main_ramflag = 5;
  m_RR_enables |= RAMROM_FLAG_DISKROM; // Forceer de DiskROM-vlag aan
  m_RR_bankreg = 0;
  m_bFullRedrawNeeded = true;

  SetRRPtrs();
  // CoreID opslaan
  m_Mmc.SetEmulator(this);
  CLogger::Get()->Write("emulator", LogNotice, "Core %u gekoppeld aan AtomMMC map: %s", nCoreId, s_CoreFolderNames[nCoreId]);
  m_Mmc.Initialize(s_CoreFolderNames[nCoreId]);
  CLogger::Get()->Write("emulator", LogDebug, "Core %u: MMC initialized", nCoreId);
  m_Pia.Initialize();
  CLogger::Get()->Write("emulator", LogDebug, "Core %u: PIA initialized", nCoreId);
  Reset();
  CLogger::Get()->Write("emulator", LogNotice, "Core %u: Reset completed", nCoreId);
  m_bInitialized = true;

  CLogger::Get()->Write("emulator", LogNotice, "Core %u: Initialize() done", nCoreId);
  return true;
}

void CAtomEmulator::KeyDown(uint8_t scancode)
{
  if (scancode < 128)
  {
    m_aKeyState[scancode] = 1;
    m_Pia.KeyDown(scancode);
  }
}

void CAtomEmulator::KeyUp(uint8_t scancode)
{
  if (scancode < 128)
  {
    m_aKeyState[scancode] = 0;
    m_Pia.KeyUp(scancode);
  }
}

int CAtomEmulator::RamEnabled(uint16_t addr)
{
  return ((addr < 0x400) || ((addr >= 0x0400) && (addr < 0x0A00) && (m_main_ramflag > 3)) || ((addr >= 0x0B00) && (addr < 0x2000) && (m_main_ramflag > 3)) || ((addr >= 0x0A00) && (addr < 0x0B00) && (m_main_ramflag > 4)) || ((addr >= 0x2800) && (addr < 0x3C00) && (m_main_ramflag > 0)) || ((addr >= 0x2000) && (addr < 0x2800) && (m_main_ramflag > 1)) || ((addr >= 0x3C00) && (addr < 0x4000) && (m_main_ramflag > 1)) || ((addr >= 0x4000) && (addr < 0x8000) && (m_main_ramflag > 2)) || m_ramrom_enable);
}

#if USE_HW_GPIO
// Globale eigenaar van de exclusieve hardware (255 = vrij, 0..3 = Core ID)
volatile unsigned nHardware = 255;

// Houdt per core bij of deze een BREAK/Reset heeft gehad en dus gerechtigd is om te claimen
static volatile bool s_bCanClaimHardware[4] = {true, true, true, true};

// Exclusieve Hardware Range (Zonder $B000-$B003 voor de PIA en zonder $B100-$B4FF voor Shared RAM)
// Pas deze range gerust aan naar het specifieke adres van jouw hardware (bijv. $B800-$BFE0 voor de VIA)
static inline bool IsExclusiveHwAddress(uint16_t addr)
{
  return ((addr >= 0xB004 && addr <= 0xB0FF) || (addr >= 0xB800 && addr <= 0xBFE0));
}

// Probeert de hardware te claimen als deze vrij is (255) EN deze core na een Break mag claimen
static bool TryAccessExclusiveHardware(unsigned coreId)
{
  unsigned currentOwner = __atomic_load_n(&nHardware, __ATOMIC_ACQUIRE);

  if (currentOwner == coreId)
  {
    return true; // Deze core heeft de claim al
  }

  if (currentOwner == 255 && s_bCanClaimHardware[coreId])
  {
    unsigned expected = 255;
    if (__atomic_compare_exchange_n(&nHardware, &expected, coreId, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
    {
      // Zodra één core claimt, moeten andere cores eerst een Break doen nadat hij weer vrijkomt
      for (int i = 0; i < 4; i++)
      {
        if ((unsigned)i != coreId)
          s_bCanClaimHardware[i] = false;
      }
      CLogger::Get()->Write("HWClaim", LogNotice, "Core %u heeft de fysieke hardware geclaimd!", coreId);
      return true;
    }
  }

  return false; // Niet beschikbaar voor deze core -> val terug op emulatie
}

/*
Waarom deze volgorde bij de afbouw na de Hold Time belangrijk is:
Na de neergaande flank van $\Phi2$ blijven Data, Adres en R/W eerst
gegarandeerd $>30\text{ ns}$ ongewijzigd staan.
Daarna gaat eerst de databus op input (GpioSetDataDirectionIn()),
gevolgd door R/W naar Hoog (Read) en pas als laatste het adres naar $0000.
Daarmee voorkom je dat de 6522 tijdens het omschakelen van R/W heel kort
denkt dat er een Read op het actieve adres plaatsvindt en zijn buffers
opent terwijl de Pi nog data uitstuurt.
*/

static uint8_t BusReadCycle(uint16_t addr)
{
  s_GpioBusLock.Acquire();

  // 1. Wacht op een verse neergaande flank van Phi2 (start van de 500 ns lage fase)
  while (!(read32(ARM_GPIO_GPLEV0) & (1 << PIN_PHI2)))
  {
  }
  while ((read32(ARM_GPIO_GPLEV0) & (1 << PIN_PHI2)))
  {
  }

  // --- FASE 1: Phi2 is net LAAG geworden (~500 ns de tijd) ---
  write32(ARM_GPIO_GPSET0, (1 << PIN_RW)); // R/W = Hoog (Read)
  GpioSetDataDirectionIn();                // Databus = Input
  GpioSetAddress(addr);                    // Zet het hardware-adres op de bus

  // 2. Wacht tot Phi2 HOOG wordt
  while (!(read32(ARM_GPIO_GPLEV0) & (1 << PIN_PHI2)))
  {
  }

  // --- FASE 2: Phi2 is HOOG (~500 ns) ---
  // Wacht ~350-400 ns zodat de 6522 de data stabiel op de bus heeft staan
  for (volatile int i = 0; i < 100; i++)
  {
    asm volatile("nop");
  }

  // Lees D0..D7 in terwijl Phi2 nog hoog is (vóór de neergaande flank)
  uint8_t data = GpioReadData();

  // 3. Wacht op de neergaande flank van Phi2 (einde actieve cyclus)
  while (read32(ARM_GPIO_GPLEV0) & (1 << PIN_PHI2))
  {
  }

  // --- HOLD TIME (> 30 ns) ---
  // Houd adres en R/W nog minimaal 30-50 ns stabiel nadat Phi2 laag is geworden
  for (volatile int i = 0; i < 15; i++)
  {
    asm volatile("nop");
  }

  // --- VEILIGE RUSTSTAND ---
  GpioSetAddress(0x0000);

  s_GpioBusLock.Release();
  return data;
}

static void BusWriteCycle(uint16_t addr, uint8_t val)
{
  s_GpioBusLock.Acquire();

  // 1. Synchroniseer op de neergaande flank van Phi2 (start van de 500 ns lage fase)
  while (!(read32(ARM_GPIO_GPLEV0) & (1 << PIN_PHI2)))
  {
  }
  while ((read32(ARM_GPIO_GPLEV0) & (1 << PIN_PHI2)))
  {
  }

  // --- FASE 1: Phi2 is net LAAG geworden ---
  write32(ARM_GPIO_GPCLR0, (1 << PIN_RW)); // R/W = Laag (Write)
  GpioSetAddress(addr);                    // Adres op de bus
  GpioSetDataDirectionOut();               // Databus = Output
  GpioSetData(val);                        // Waarde op D0..D7

  // 2. Wacht tot Phi2 HOOG wordt
  while (!(read32(ARM_GPIO_GPLEV0) & (1 << PIN_PHI2)))
  {
  }

  // 3. Wacht op de neergaande flank van Phi2 (hier klokt de hardware de data in)
  while (read32(ARM_GPIO_GPLEV0) & (1 << PIN_PHI2))
  {
  }

  // --- HOLD TIME (> 30 ns) ---
  // Houd Data, Adres en R/W minimaal 30-50 ns stabiel op de bus ná de neergaande flank!
  for (volatile int i = 0; i < 15; i++)
  {
    asm volatile("nop");
  }

  // --- VEILIGE RUSTSTAND (Phi2 is nu ~50 ns LAAG, nog ~450 ns over) ---
  GpioSetDataDirectionIn();                // 1. Databus hoogohmig
  write32(ARM_GPIO_GPSET0, (1 << PIN_RW)); // 2. R/W terug naar Read (1)
  GpioSetAddress(0x0000);                  // 3. Adresbus op $0000 (deselecteer IO)

  s_GpioBusLock.Release();
}
#endif

uint8_t CAtomEmulator::ReadMem(uint16_t addr)
{
  uint8_t val = 0;
  uint8_t addrh = (addr >> 8);
  int ram_enabled = RamEnabled(addr);

#if USE_HW_GPIO
  // Sample externe inputs (Reset knop, NMI, IRQ)
  GpioSyncControlInputs(this);

  // Als dit adres in de exclusieve hardware range valt én deze core heeft/krijgt de claim:
  if (IsExclusiveHwAddress(addr) && TryAccessExclusiveHardware(m_nCoreId))
  {
    val = BusReadCycle(addr);

    return val;
  }
#endif
#ifdef debugger
  m_Debugger.DebugRead(addr, val);
#endif

  if (m_pc == addr)
    m_fetchc[addr] = 31;
  else
    m_readc[addr] = 31;

  // 1. Shared pages tussen cores ($B100..$B4FF): page $B1+n is van core n
  if (addr >= 0xB100 && addr <= 0xB4FF)
  {
    val = __atomic_load_n(&g_SharedAtomPages[addr - 0xB100], __ATOMIC_ACQUIRE);
#ifdef debugger
    m_Debugger.DebugRead(addr, val);
#endif
    return val;
  }

  int i = (addr & 0xFC00);

  // 2. FDC / RAM blok ($0800..$0BFF)
  if (i == 0x0800)
  {
    if ((addr & 0x0F00) == 0x0A00)
    {
      if (m_ramrom_enable || ram_enabled)
        val = m_pRam[addr];
      else
        val = addrh;
    }
    else
    {
      val = ram_enabled ? m_pRam[addr] : addrh;
    }
  }
  // 3. Laag RAM ($0000..$6FFF)
  else if (i <= 0x6C00)
  {
    val = ram_enabled ? m_pRam[addr] : addrh;
  }
  // 4. Uitgebreid RAM ($7000..$7FFF)
  else if (i <= 0x7C00)
  {
    if (!m_ramrom_enable || (m_RR_enables & RAMROM_FLAG_EXTRAM) == 0)
      val = m_pRam[addr];
    else
      val = ram_enabled ? m_pRam[addr] : addrh;
  }
  // 5. Video RAM & Uitbreidings-RAM boven scherm ($8000..$9FFF)
  else if (i <= 0x9C00)
  {
    if (m_snow && m_cycles >= 0 && m_cycles < 32)
      m_fetcheddat[31 - m_cycles] = m_pRam[addr];

    val = (addr < m_vid_top) ? m_pRam[addr] : addrh;
  }
  // 6. Utility ROM / RAMROM bank ($A000..$AFFF)
  else if (i <= 0xAC00)
  {
    val = (m_pUtilityPtr != nullptr) ? m_pUtilityPtr[addr & 0x0FFF] : 0xFF;
  }
  // 7. I/O Apparaten ($B000..$BFFF)
  else if (i == 0xB000)
  {
    val = m_Pia.Read(addr);
    if (addr == 0xB002)
    {
      // Bit 7 is Active-LOW: 0 tijdens VBLANK/Sync, 1 tijdens actief beeld
      if (IsFieldSyncActive())
        val &= ~0x80;
      else
        val |= 0x80;

      // Bit 3 (PB3 / CSS): Status uitlezen
      if (m_nCss)
        val |= 0x08;
      else
        val &= ~0x08;
    }
  }
  else if ((addr & 0xFF00) == 0xB500) // AtomMMC op page $B5xx
  {
    val = m_Mmc.Read(addr & 0x0F);
  }
  else if (i == 0xB800) // 6522 VIA
  {
    val = m_Via.Read(addr);
    // IRQ STAP 1: zoals Atomulator updateIFR(), direct na de registeraccess.
    // Een timer-read kan IFR wissen; wacht niet op een volgende PollTime().
    m_interrupt = (m_Via.IsInterruptPending() || m_nExternalIrq) ? 1 : 0;
  }
  else if (i == 0xBC00) // RAMROM / SID registers
  {
    if (m_sndatomsid && (addr >= 0xBDC0) && (addr <= 0xBDDF))
    {
      val = SIDRead(addr & 0x1F);
    }
    else if (addr == 0xBFE1)
    {
      val = m_nCoreId;
    }
    else if (addr == 0xBFE2)
    {
      // Haal actuele systeemtijd op via Circle Timer
      u64 us = CTimer::Get()->GetClockTicks64();
      u64 total_seconds = us / 1000000;
      u32 ms = (us % 1000000) / 1000; // 0..999 ms

      // Tijd berekening (UTC epoch of uptime rollover)
      u32 sec = total_seconds % 60;
      u32 total_min = total_seconds / 60;
      u32 min = total_min % 60;
      u32 total_hours = total_min / 60;
      u32 hour = total_hours % 24;

      // Kalender berekening vanaf Unix Epoch (1-1-1970 was een donderdag = index 3)
      u32 days = total_hours / 24;
      u32 dayOfWeek = (days + 3) % 7; // 0 = Maandag, 6 = Zondag

      // Vereenvoudigde datum-berekening (jaren en maanden)
      u32 year = 1970;
      while (true)
      {
        bool leap = (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));
        u32 daysInYear = leap ? 366 : 365;
        if (days < daysInYear)
          break;
        days -= daysInYear;
        year++;
      }

      static const u8 daysPerMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
      bool leap = (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));
      u32 month = 0;
      for (; month < 12; month++)
      {
        u32 dim = daysPerMonth[month];
        if (month == 1 && leap)
          dim++;
        if (days < dim)
          break;
        days -= dim;
      }
      u32 dayOfMonth = days + 1; // 1..31
      u32 monthNum = month + 1;  // 1..12

      switch (m_nRtcIndex)
      {
      case 0: // Index 0: Status / Aantal beschikbare registers
        val = 8;
        break;
      case 1: // Dag van de week (0 = Maandag .. 6 = Zondag)
        val = (uint8_t)dayOfWeek;
        break;
      case 2: // Dag van de maand (1..31)
        val = (uint8_t)dayOfMonth;
        break;
      case 3: // Maandnummer (1..12)
        val = (uint8_t)monthNum;
        break;
      case 4: // Jaar (0..99)
        val = (uint8_t)(year % 100);
        break;
      case 5: // Uur (0..23)
        val = (uint8_t)hour;
        break;
      case 6: // Minuten (0..59)
        val = (uint8_t)min;
        break;
      case 7: // Seconden (0..59)
        val = (uint8_t)sec;
        break;
      case 8: // Milliseconden geschaald naar 0..255 (ms * 255 / 1000)
        val = (uint8_t)((ms * 255) / 1000);
        break;
      default:
        val = 0;
        break;
      }
    }
    else if (addr == 0xBFE4) // wifi status read
    {
      return m_pKernel->GetWifiStatus(); // 0 = verbonden, 1 = niet verbonden
    }
    else if (m_ramrom_enable)
    {
      switch (addr)
      {
      case 0xBFFF:
        val = (0xB0 | (m_RR_bankreg & 0x0F));
        break;
      case 0xBFFE:
        val = (0xB0 | (m_RR_enables & 0x0F));
        break;
      case 0xBFFD:
        val = (0xB0 | (m_RR_jumpers & 0x0F));
        break;
      default:
        val = addrh;
        break;
      }
    }
    else
    {
      val = addrh;
    }
  }
  // 8. Hoge ROMs ($C000..$FFFF)
  else if (i <= 0xCC00) // BASIC ($C000..$CFFF)
  {
    val = (m_pABasicPtr != nullptr) ? m_pABasicPtr[addr & 0x0FFF] : 0xFF;
  }
  else if (i <= 0xDC00) // Floating point ($D000..$DFFF)
  {
    val = (m_pAFloatPtr != nullptr) ? m_pAFloatPtr[addr & 0x0FFF] : 0xFF;
  }
  else if (i <= 0xEC00) // DOS ROM ($E000..$EFFF)
  {
    val = (m_pDosRomPtr != nullptr) ? m_pDosRomPtr[addr & 0x0FFF] : 0xFF;
  }
  else // Kernel ($F000..$FFFF)
  {
    val = (m_pAKernelPtr != nullptr) ? m_pAKernelPtr[addr & 0x0FFF] : 0xFF;
  }
#ifdef debugger
  m_Debugger.DebugRead(addr, val);
#endif
  return val;
}

void CAtomEmulator::WriteMem(uint16_t addr, uint8_t val)
{
#ifdef debugger
  m_Debugger.DebugWrite(addr, val);
#endif
  m_writec[addr] = 31;

  // 1. Gedeeld geheugen tussen cores ($B100 - $B4FF)
  if (addr >= 0xB100 && addr <= 0xB4FF)
  {
    uint8_t page = (uint8_t)((addr >> 8) - 0xB1);

    // Alleen de eigenaar-core mag naar zijn eigen pagina schrijven
    if (m_nCoreId == page)
    {
      __atomic_store_n(&g_SharedAtomPages[addr - 0xB100], val, __ATOMIC_RELEASE);
    }
    return;
  }

#if USE_HW_GPIO
  // Exclusieve hardware afhandeling: alleen als deze core de claim heeft of krijgt
  if (IsExclusiveHwAddress(addr) && TryAccessExclusiveHardware(m_nCoreId))
  {
    BusWriteCycle(addr, val);
    return;
  }
#endif

  int i = (addr & 0xFC00);
  int ram_enabled = RamEnabled(addr);

  // 2. FDC / RAM blok ($0800 - $0BFF)
  if (i == 0x0800)
  {
    if ((addr & 0x0F00) == 0x0A00)
    {
      if ((m_ramrom_enable && RR_BLKA_enabled()) || (!m_ramrom_enable && ram_enabled))
      {
        if (ram_enabled)
          m_pRam[addr] = val;
      }
    }
    else
    {
      if (ram_enabled)
        m_pRam[addr] = val;
    }
    return;
  }

  // 3. Standaard RAM ($0000 - $6FFF)
  if (i <= 0x6C00)
  {
    if (ram_enabled)
      m_pRam[addr] = val;
    return;
  }

  // 4. Uitgebreid RAM ($7000 - $7FFF)
  if (i <= 0x7C00)
  {
    if ((!m_ramrom_enable || (m_RR_enables & RAMROM_FLAG_EXTRAM) == 0) || (ram_enabled && !m_ramrom_enable))
    {
      m_pRam[addr] = val;
    }
    return;
  }

  // 5. Video RAM ($8000 - $9FFF)
  if (i <= 0x9C00)
  {
    if (m_snow && m_cycles >= 0 && m_cycles < 32)
      m_fetcheddat[31 - m_cycles] = val;

    if (addr < m_vid_top)
    {
      m_pRam[addr] = val;
      if (addr >= 0x7FFF)
        m_bVRAMChanged = true;
    }
    return;
  }

  // 6. Utility RAM ($A000 - $AFFF)
  if (i <= 0xAC00)
  {
    if (m_ramrom_enable && (m_RR_enables & RAMROM_FLAG_EXTRAM) && (m_RR_bankreg == 0))
    {
      if (m_pUtilityPtr != nullptr)
        m_pUtilityPtr[addr & 0x0FFF] = val;
    }
    return;
  }

  // 7. PIA 8255 ($B000 - $B3FF)
  if (i == 0xB000)
  {
    if (addr == 0xB000)
    {
      // 7. PIA 8255 ($B000 - $B3FF)
      m_Pia.Write(addr, val);
      m_nGfxMode = m_Pia.GetGfxMode();
      return;
    }
    //  static uint8_t s_nLastB000Written = 0xFF;
    //
    //  // Alleen actie ondernemen als er daadwerkelijk een bit veranderd is
    //  if (val != s_nLastB000Written)
    //  {
    //    uint8_t changedBits = val ^ s_nLastB000Written;
    //
    //    // Wijziging op de hoge 4 bits (intern)
    //    if (changedBits & 0xF0)
    //    {
    //      m_Pia.Write(addr, val);
    //      m_nGfxMode = m_Pia.GetGfxMode();
    //    }
    //
    //    // #if USE_HW_GPIO
    //    //         // Wijziging op de lage 4 bits (externe hardware)
    //    //         if (changedBits & 0x0F)
    //    //         {
    //    //           BusWriteCycle(0xB000, val & 0x0F);
    //    //         }
    //    // #endif
    //    s_nLastB000Written = val;
    //  }
    //    return;

    uint8_t oldCss = m_nCss;

    m_Pia.Write(addr, val);
    m_nGfxMode = m_Pia.GetGfxMode();
    // VIDEO CSS: gebruik de PIA-uitgang zelf. Atomulator encodeert CSS als
    // 0 of 2, wat de MC6847 kleurindex-tabellen als hoge palettebank gebruiken.
    m_nCss = m_Pia.GetCss();

    if (m_nCss != oldCss)
    {
      // VIDEO CSS TRACE: hoogstens eens per 8 frames loggen, zodat een
      // scanline-effect de seriële logger niet continu belast.
      if (m_nPaletteTraceFrame - m_nLastCssWriteTraceFrame >= 8)
      {
        CLogger::Get()->Write("VIDEO_CSS", LogNotice,
                              "PIA write core=%u css=%u mode=%u line=%d cycles=%d T1=%d IFR=%02X IRQ=%d",
                              m_nCoreId, m_nCss, m_nGfxMode, m_lns, m_totcyc,
                              m_Via.GetT1C(), m_Via.GetIFR(), m_interrupt);
        m_nLastCssWriteTraceFrame = m_nPaletteTraceFrame;
      }

      int currentRow = (int)(m_lns / 12);
      if (currentRow < 0)
        currentRow = 0;

      if (currentRow < 16)
      {
        memset(&m_aRowCss[currentRow], m_nCss, 16 - currentRow);
      }

      memset(m_LastTextVRAM, 0xFF, sizeof(m_LastTextVRAM));
      CAtomRunner::Get()->InvalidateQuadrantVRAM(m_nCoreId);
      m_bFullRedrawNeeded = true;
      m_bVRAMChanged = true;
    }
    return;
  }
  // 8. AtomMMC Registers ($B500 - $B50F)
  if ((addr & 0xFF00) == 0xB500)
  {
    if ((addr & 0xFFF0) == 0xB500)
    {
      m_Mmc.Write(addr & 0x0F, val);
    }
    return;
  }

  // 9. 6522 VIA ($B800 - $BBFF)
  if (i == 0xB800)
  {
    if (addr < 0xB810)
    {
      m_Via.Write(addr, val);
      // IRQ STAP 1: volg Atomulator updateIFR() ook bij acknowledge/IER-writes.
      // De laatste RMW-write kan na PollTime() vallen; behoud een externe IRQ.
      m_interrupt = (m_Via.IsInterruptPending() || m_nExternalIrq) ? 1 : 0;
    }

    if (addr == 0xB800 || addr == 0xB801)
    {
      uint8_t printerChar = val & 0x7F;
      if (printerChar >= 0x20 || printerChar == 0x0A || printerChar == 0x0C || printerChar == 0x0D)
      {
        if (!g_bTrueFullscreen)
        {
          if (CAtomRunner::Get() != nullptr && CAtomRunner::Get()->GetConsole() != nullptr)
          {
            CAtomRunner::Get()->GetConsole()->WriteChar((char)printerChar);
          }
        }
      }
    }
    return;
  }

  // 10. RAMROM Registers / Bank Switching / SID ($BC00 - $BFFF)
  if (i == 0xBC00)
  {
    if (m_sndatomsid && (addr >= 0xBDC0) && (addr <= 0xBDDF))
    {
      SIDWrite(addr & 0x1F, val);
      return;
    }
    if (addr == 0xBFE2)
    {
      m_nRtcIndex = val;
      return;
    }
    if (addr == 0xBFE3)
    {
      HandleWifiConfigWrite(val);
      return;
    }

    if (m_ramrom_enable)
    {
      if (addr == 0xBFFF)
      {
        m_RR_bankreg = val & 0x0F;
        SetRRPtrs();
        return;
      }
      else if (addr == 0xBFFE)
      {
        m_RR_enables = val & 0x0F;
        SetRRPtrs();
        return;
      }
    }
    return;
  }
}

inline uint16_t CAtomEmulator::GetSW()
{
  uint16_t temp = ReadMem(m_pc);
  m_pc++;
  temp |= (ReadMem(m_pc) << 8);
  m_pc++;
  return temp;
}

void CAtomEmulator::Reset()
{
  CLogger::Get()->Write("emulator", LogNotice, "Core %u: Reset() gestart", m_nCoreId);

#if USE_HW_GPIO
  unsigned currentOwner = __atomic_load_n(&nHardware, __ATOMIC_ACQUIRE);
  if (currentOwner == m_nCoreId)
  {
    __atomic_store_n(&nHardware, 255, __ATOMIC_RELEASE);
    CLogger::Get()->Write("HWClaim", LogNotice, "Core %u gaf hardware vrij bij Reset (nHardware=255)", m_nCoreId);
  }
  s_bCanClaimHardware[m_nCoreId] = true;
#endif

  m_Via.Reset();
  m_Pia.Reset();
  m_Mmc.Reset();
  m_nGfxMode = 0;
  m_nCss = 0;
  m_nPaletteTraceFrame = 0;
  m_nLastIrqTraceFrame = 0xFFFFFFF8;
  m_nLastCssWriteTraceFrame = 0xFFFFFFF8;
  m_nLastCssRasterTraceFrame = 0xFFFFFFF8;
  m_nLastRasterCss = 0;
  ResetROM();

  // Lees resetvector uit $FFFC / $FFFD
  uint8_t lo = ReadMem(0xFFFC);
  uint8_t hi = ReadMem(0xFFFD);
  m_pc = lo | (hi << 8);

  CLogger::Get()->Write("emulator", LogNotice, "Core %u: Reset vector gelezen -> $%02X%02X -> PC = $%04X",
                        m_nCoreId, (unsigned)hi, (unsigned)lo, (unsigned)m_pc);

  m_p.i = 1;
  m_s = 0xFF;
  m_nmi = m_oldnmi = m_nmilock = 0;
  m_nExternalIrq = 0;
  // IRQ: reset mag geen oud herkend verzoek of oude lijnstatus laten staan.
  m_interrupt = 0;
  m_skipint = 0;

  CLogger::Get()->Write("emulator", LogNotice, "Core %u: Reset() voltooid (S=%02X, I=%u)", m_nCoreId, m_s, m_p.i);
  // Debug: Voer de eerste paar instructies vanaf PC=$FF3F direct uit of log ze
  CLogger::Get()->Write("emulator", LogNotice, "Core %u gestart op PC=$%04X, Eerste opcode = $%02X",
                        m_nCoreId, (unsigned)m_pc, (unsigned)ReadMem(m_pc));
}

void CAtomEmulator::PollTime(int c)
{
  m_cycles -= c;
  m_tapecyc -= (c << 2);
  if (m_tapecyc < 0)
  {
    m_Pia.PollTape();
  }
  m_totcyc += c;

  // TIMING: de VIA bezit nu zelf decrement, underflow en herlaadcycli.
  m_Via.UpdateTimers(c);
  m_interrupt = (m_Via.IsInterruptPending() || m_nExternalIrq) ? 1 : 0;
}

void CAtomEmulator::Update(void)
{
  // TIMING: voer één veld uit met hetzelfde scanlijnbudget als Atomulator.
  // PollTime(c) blijft de timer per CPU-instructieklok bijwerken; turbo vergroot
  // alleen het aantal CPU-cycli per scanlijn, niet de videolijnfrequentie.
  const int frameLines = m_bPAL ? 312 : 262;
  const int cyclesPerLine = 64 * (m_bTurbo ? 5 : 1);
  Exec6502(frameLines, cyclesPerLine);

  // -------------------------------------------------------------------------
  // 2. Scherm- en animatielogica
  // -------------------------------------------------------------------------
  if (g_WelcomeAnim.IsPlaying(m_nCoreId))
  {
    m_bFullRedrawNeeded = true;
    return;
  }

  if (m_bVRAMChanged || ++m_fskipcount >= 10 || m_bFullRedrawNeeded)
  {
    m_fskipcount = 0;

    if (m_nGfxMode == 0)
    {
      // Tekstmodus: geef atom.cpp de vrije hand!
      m_bFullRedrawNeeded = false;
      m_bVRAMChanged = true;
    }
    else // grafische modus 1..15
    {
      // RASTER: bitmapregels zijn tijdens Exec6502 opgebouwd met de
      // mode/CSS van dat rastermoment; geen eindwaarde over het frame tekenen.
      m_bFullRedrawNeeded = false;
    }
  }
}
void CAtomEmulator::RenderRasterLine(int physicalLine)
{
  // MODE: behoud de bestaande Atom->VDG-modusvertaling voor de bitmapdecoder.
  u8 vdgMode = m_nGfxMode;
  switch (m_nGfxMode)
  {
  case 1:
    vdgMode = 1;
    break;
  case 2:
    vdgMode = 7;
    break;
  case 3:
    vdgMode = 13;
    break;
  case 4:
    vdgMode = 15;
    break;
  default:
    break;
  }

  // RASTER: sample mode en CSS nu, bij de scanlijn, zoals Atomulator drawline().
  m_Video.RenderLine(physicalLine, m_pRam, vdgMode, m_nCss);

  // VIDEO CSS TRACE: bevestig dat de CSS-write de pixelbuffer bereikt. Tel
  // alleen palettebankpixels op overgangslijnen; normale scanlines blijven snel.
  if (m_nCss != m_nLastRasterCss)
  {
    if (m_nPaletteTraceFrame - m_nLastCssRasterTraceFrame >= 8)
    {
      const u8 *line = m_Video.GetVRAM() + physicalLine * 256;
      unsigned css0Pixels = 0, css2Pixels = 0;
      for (unsigned x = 0; x < 256; ++x)
      {
        if (line[x] >= 1 && line[x] <= 4)
          ++css0Pixels;
        else if (line[x] >= 5 && line[x] <= 8)
          ++css2Pixels;
      }
      CLogger::Get()->Write("VIDEO_CSS", LogNotice,
                            "raster core=%u css=%u mode=%u line=%d bank0=%u bank2=%u",
                            m_nCoreId, m_nCss, m_nGfxMode, physicalLine, css0Pixels, css2Pixels);
      m_nLastCssRasterTraceFrame = m_nPaletteTraceFrame;
    }
    m_nLastRasterCss = m_nCss;
  }
}

bool CAtomEmulator::IsFieldSyncActive(void) const
{
  // VSYNC/VBL volgt Atomulator: actief vanaf lijn 192, uit bij drawline(224).
  return (m_lns >= 192 && m_lns < 224);
}

// COMPATIBILITEIT TOETSENBORD: herstel de oorspronkelijke CPU-uitvoering.
// De brede omzetting naar buscycli is teruggedraaid na de gemelde ASDF -> GUB@
// regressie. De afzonderlijke VIA-correcties blijven via PollTime() actief.
void CAtomEmulator::Exec6502(int linenum, int cpl)
{
  uint16_t addr;
  uint8_t temp, opcode;
  int tempi, oldcyc;
  int8_t offset;
  int c;

  (void)c;

  auto push = [this](uint8_t val)
  {
    WriteMem(0x100 + (m_s--), val); // Stack schrijven via WriteMem
  };

  auto pull = [this]() -> uint8_t
  {
    return ReadMem(0x100 + (++m_s)); // Stack lezen via ReadMem
  };

  auto setzn = [this](uint8_t val)
  {
    m_p.z = (val == 0);
    m_p.n = ((val & 0x80) != 0);
  };

  auto getw = [this]() -> uint16_t
  {
    uint16_t tempw = ReadMem(m_pc);
    m_pc++;
    tempw |= (ReadMem(m_pc) << 8);
    m_pc++;
    return tempw;
  };

  auto ADC = [this, setzn](uint8_t tempval)
  {
    if (!m_p.d)
    {
      uint16_t tempw = (m_a + tempval + (m_p.c ? 1 : 0));
      m_p.v = (!((m_a ^ tempval) & 0x80) && ((m_a ^ tempw) & 0x80));
      m_a = tempw & 0xFF;
      m_p.c = (tempw > 0xFF);
      setzn(m_a);
    }
    else
    {
      int ah = 0;
      m_p.z = m_p.n = 0;
      uint8_t tempb = m_a + tempval + (m_p.c ? 1 : 0);
      if (!tempb)
        m_p.z = 1;
      int al = (m_a & 0xF) + (tempval & 0xF) + (m_p.c ? 1 : 0);
      if (al > 9)
      {
        al -= 10;
        al &= 0xF;
        ah = 1;
      }
      ah += ((m_a >> 4) + (tempval >> 4));
      if (ah & 8)
        m_p.n = 1;
      m_p.v = (((ah << 4) ^ m_a) & 128) && !((m_a ^ tempval) & 128);
      m_p.c = 0;
      if (ah > 9)
      {
        m_p.c = 1;
        ah -= 10;
        ah &= 0xF;
      }
      m_a = (al & 0xF) | (ah << 4);
    }
  };

  auto SBC = [this, setzn](uint8_t tempval)
  {
    if (!m_p.d)
    {
      uint16_t tempw = m_a - tempval - (m_p.c ? 0 : 1);
      int16_t tempv = (int16_t)m_a - (int16_t)tempval - (int16_t)(m_p.c ? 0 : 1);
      m_p.v = (((m_a ^ tempval) & 0x80) && ((m_a ^ tempw) & 0x80));
      m_p.c = (tempv >= 0);
      m_a = tempw & 0xFF;
      setzn(m_a);
    }
    else
    {
      int hc = 0;
      m_p.z = m_p.n = 0;
      uint8_t tempb = m_a - tempval - ((m_p.c) ? 0 : 1);
      if (!tempb)
        m_p.z = 1;
      int al = (m_a & 15) - (tempval & 15) - ((m_p.c) ? 0 : 1);
      if (al & 16)
      {
        al -= 6;
        al &= 0xF;
        hc = 1;
      }
      int ah = (m_a >> 4) - (tempval >> 4);
      if (hc)
        ah--;
      if ((m_a - (tempval + ((m_p.c) ? 0 : 1))) & 0x80)
        m_p.n = 1;
      m_p.v = ((m_a ^ tempval) & 0x80) && ((m_a ^ tempb) & 0x80);
      m_p.c = 1;
      if (ah & 16)
      {
        m_p.c = 0;
        ah -= 6;
        ah &= 0xF;
      }
      m_a = (al & 0xF) | ((ah & 0xF) << 4);
    }
  };

  // m_nGfxMode = m_Pia.GetGfxMode(); // to much love will kill you in the end...

  static u32 s_nFrameCounter = 0;
  static u32 s_nInstructionCount = 0;
  u32 startIns = m_ins;

  // Tekstregels beginnen elk frame met de actuele CSS; latere PIA-writes
  // overschrijven vanaf hun rasterregel, zoals de scanlijnrenderer dat doet.
  memset(m_aRowCss, m_nCss, sizeof(m_aRowCss));

  // ATOMULATOR RASTER: het beeld wordt vóór de CPU-cycli van iedere lijn
  // opgebouwd. Twee halve lijnen houden de CPU/VIA-fase gelijk aan Atomulator.
  const int halflineCount = (cpl > 1) ? 2 : 1;
  const int cyclesPerHalfline = (cpl > 1) ? (cpl >> 1) : cpl;

  for (int line = 0; line < linenum; ++line)
  {
    m_lns = line;
    if (line < 192)
    {
      // ATOMULATOR RASTER: CSS en grafische mode worden op de lijnstart bemonsterd.
      RenderRasterLine(line);
    }

    for (int halfline = 0; halfline < halflineCount; ++halfline)
    {
      // Atomulator pollt audio per halve lijn, vóór het CPU-budget.
      PollSound();
      m_cycles += cyclesPerHalfline;

      while (m_cycles > 0)
      {
    oldcyc = m_cycles;
    if (m_skipint == 1)
      m_skipint = 0;

    opcode = ReadMem(m_pc);
    m_pc++;

    switch (opcode)
    {
    case 0x00: /* BRK */
      m_pc++;
      push(m_pc >> 8);
      push(m_pc & 0xFF);
      temp = 0x30;
      if (m_p.c)
        temp |= 1;
      if (m_p.z)
        temp |= 2;
      if (m_p.i)
        temp |= 4;
      if (m_p.d)
        temp |= 8;
      if (m_p.v)
        temp |= 0x40;
      if (m_p.n)
        temp |= 0x80;
      push(temp);
      m_pc = ReadMem(0xFFFE) | (ReadMem(0xFFFF) << 8);
      m_p.i = 1;
      PollTime(7);
      break;

    case 0x01: /* ORA (,x) */
      temp = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      addr = ReadMem(temp) | (ReadMem((temp + 1) & 0xFF) << 8);
      m_a |= ReadMem(addr);
      setzn(m_a);
      PollTime(6);
      break;

    case 0x05: /* ORA zp */
      addr = ReadMem(m_pc);
      m_pc++;
      m_a |= ReadMem(addr);
      setzn(m_a);
      PollTime(3);
      break;

    case 0x06: /* ASL zp */
      addr = ReadMem(m_pc);
      m_pc++;
      temp = ReadMem(addr);
      m_p.c = (temp & 0x80) != 0;
      temp <<= 1;
      setzn(temp);
      WriteMem(addr, temp);
      PollTime(5);
      break;

    case 0x08: /* PHP */
      temp = 0x30;
      if (m_p.c)
        temp |= 1;
      if (m_p.z)
        temp |= 2;
      if (m_p.i)
        temp |= 4;
      if (m_p.d)
        temp |= 8;
      if (m_p.v)
        temp |= 0x40;
      if (m_p.n)
        temp |= 0x80;
      push(temp);
      PollTime(3);
      break;

    case 0x09: /* ORA imm */
      m_a |= ReadMem(m_pc);
      m_pc++;
      setzn(m_a);
      PollTime(2);
      break;

    case 0x0A: /* ASL A */
      m_p.c = (m_a & 0x80) != 0;
      m_a = (m_a << 1) & 0xFF;
      setzn(m_a);
      PollTime(2);
      break;

    case 0x0B: /* ANC imm */
      m_a &= ReadMem(m_pc);
      m_pc++;
      setzn(m_a);
      m_p.c = m_p.n;
      PollTime(2);
      break;

    case 0x0D: /* ORA abs */
      addr = getw();
      m_a |= ReadMem(addr);
      setzn(m_a);
      PollTime(4);
      break;

    case 0x0E: /* ASL abs */
      addr = getw();
      temp = ReadMem(addr);
      m_p.c = (temp & 0x80) != 0;
      temp <<= 1;
      setzn(temp);
      WriteMem(addr, temp);
      PollTime(6);
      break;

    case 0x10: /* BPL */
      offset = (int8_t)ReadMem(m_pc);
      m_pc++;
      temp = 2;
      if (!m_p.n)
      {
        temp++;
        if ((m_pc & 0xFF00) ^ ((m_pc + offset) & 0xFF00))
          temp++;
        m_pc += offset;
      }
      PollTime(temp);
      break;

    case 0x11: /* ORA (),y */
      temp = ReadMem(m_pc);
      m_pc++;
      addr = ReadMem(temp) | (ReadMem((temp + 1) & 0xFF) << 8);
      if ((addr & 0xFF00) ^ ((addr + m_y) & 0xFF00))
        PollTime(1);
      m_a |= ReadMem(addr + m_y);
      setzn(m_a);
      PollTime(5);
      break;

    case 0x15: /* ORA zp,x */
      addr = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      m_a |= ReadMem(addr);
      setzn(m_a);
      PollTime(3);
      break;

    case 0x16: /* ASL zp,x */
      addr = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      temp = ReadMem(addr);
      m_p.c = (temp & 0x80) != 0;
      temp <<= 1;
      setzn(temp);
      WriteMem(addr, temp);
      PollTime(5);
      break;

    case 0x18: /* CLC */
      m_p.c = 0;
      PollTime(2);
      break;

    case 0x19: /* ORA abs,y */
      addr = getw();
      if ((addr & 0xFF00) ^ ((addr + m_y) & 0xFF00))
        PollTime(1);
      m_a |= ReadMem(addr + m_y);
      setzn(m_a);
      PollTime(4);
      break;

    case 0x1D: /* ORA abs,x */
      addr = getw();
      if ((addr & 0xFF00) ^ ((addr + m_x) & 0xFF00))
        PollTime(1);
      addr += m_x;
      m_a |= ReadMem(addr);
      setzn(m_a);
      PollTime(4);
      break;

    case 0x1E: /* ASL abs,x */
      addr = getw();
      addr += m_x;
      temp = ReadMem(addr);
      m_p.c = (temp & 0x80) != 0;
      temp <<= 1;
      WriteMem(addr, temp);
      setzn(temp);
      PollTime(7);
      break;

    case 0x20: /* JSR */
      addr = getw();
      m_pc--;
      push(m_pc >> 8);
      push(m_pc & 0xFF);
      m_pc = addr;
      PollTime(6);
      break;

    case 0x21: /* AND (,x) */
      temp = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      addr = ReadMem(temp) | (ReadMem((temp + 1) & 0xFF) << 8);
      m_a &= ReadMem(addr);
      setzn(m_a);
      PollTime(6);
      break;

    case 0x24: /* BIT zp */
      addr = ReadMem(m_pc);
      m_pc++;
      temp = ReadMem(addr);
      m_p.z = ((m_a & temp) == 0);
      m_p.v = (temp & 0x40) != 0;
      m_p.n = (temp & 0x80) != 0;
      PollTime(3);
      break;

    case 0x25: /* AND zp */
      addr = ReadMem(m_pc);
      m_pc++;
      m_a &= ReadMem(addr);
      setzn(m_a);
      PollTime(3);
      break;

    case 0x26: /* ROL zp */
      addr = ReadMem(m_pc);
      m_pc++;
      temp = ReadMem(addr);
      tempi = m_p.c;
      m_p.c = (temp & 0x80) != 0;
      temp <<= 1;
      if (tempi)
        temp |= 1;
      setzn(temp);
      WriteMem(addr, temp);
      PollTime(5);
      break;

    case 0x28: /* PLP */
      temp = pull();
      m_p.c = (temp & 1) != 0;
      m_p.z = (temp & 2) != 0;
      m_p.i = (temp & 4) != 0;
      m_p.d = (temp & 8) != 0;
      m_p.v = (temp & 0x40) != 0;
      m_p.n = (temp & 0x80) != 0;
      PollTime(4);
      break;

    case 0x29: /* AND imm */
      m_a &= ReadMem(m_pc);
      m_pc++;
      setzn(m_a);
      PollTime(2);
      break;

    case 0x2A: /* ROL A */
      tempi = m_p.c;
      m_p.c = (m_a & 0x80) != 0;
      m_a = (m_a << 1) & 0xFF;
      if (tempi)
        m_a |= 1;
      setzn(m_a);
      PollTime(2);
      break;

    case 0x2C: /* BIT abs */
      addr = getw();
      temp = ReadMem(addr);
      m_p.z = ((m_a & temp) == 0);
      m_p.v = (temp & 0x40) != 0;
      m_p.n = (temp & 0x80) != 0;
      PollTime(4);
      break;

    case 0x2D: /* AND abs */
      addr = getw();
      m_a &= ReadMem(addr);
      setzn(m_a);
      PollTime(4);
      break;

    case 0x2E: /* ROL abs */
      addr = getw();
      temp = ReadMem(addr);
      tempi = m_p.c;
      m_p.c = (temp & 0x80) != 0;
      temp <<= 1;
      if (tempi)
        temp |= 1;
      WriteMem(addr, temp);
      setzn(temp);
      PollTime(6);
      break;

    case 0x30: /* BMI */
      offset = (int8_t)ReadMem(m_pc);
      m_pc++;
      temp = 2;
      if (m_p.n)
      {
        temp++;
        if ((m_pc & 0xFF00) ^ ((m_pc + offset) & 0xFF00))
          temp++;
        m_pc += offset;
      }
      PollTime(temp);
      break;

    case 0x31: /* AND (),y */
      temp = ReadMem(m_pc);
      m_pc++;
      addr = ReadMem(temp) | (ReadMem((temp + 1) & 0xFF) << 8);
      if ((addr & 0xFF00) ^ ((addr + m_y) & 0xFF00))
        PollTime(1);
      m_a &= ReadMem(addr + m_y);
      setzn(m_a);
      PollTime(5);
      break;

    case 0x35: /* AND zp,x */
      addr = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      m_a &= ReadMem(addr);
      setzn(m_a);
      PollTime(3);
      break;

    case 0x36: /* ROL zp,x */
      addr = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      temp = ReadMem(addr);
      tempi = m_p.c;
      m_p.c = (temp & 0x80) != 0;
      temp <<= 1;
      if (tempi)
        temp |= 1;
      setzn(temp);
      WriteMem(addr, temp);
      PollTime(5);
      break;

    case 0x38: /* SEC */
      m_p.c = 1;
      PollTime(2);
      break;

    case 0x39: /* AND abs,y */
      addr = getw();
      if ((addr & 0xFF00) ^ ((addr + m_y) & 0xFF00))
        PollTime(1);
      m_a &= ReadMem(addr + m_y);
      setzn(m_a);
      PollTime(4);
      break;

    case 0x3D: /* AND abs,x */
      addr = getw();
      if ((addr & 0xFF00) ^ ((addr + m_x) & 0xFF00))
        PollTime(1);
      addr += m_x;
      m_a &= ReadMem(addr);
      setzn(m_a);
      PollTime(4);
      break;

    case 0x3E: /* ROL abs,x */
      addr = getw();
      addr += m_x;
      temp = ReadMem(addr);
      tempi = m_p.c;
      m_p.c = (temp & 0x80) != 0;
      temp <<= 1;
      if (tempi)
        temp |= 1;
      WriteMem(addr, temp);
      setzn(temp);
      PollTime(7);
      break;

    case 0x40: /* RTI */
      temp = pull();
      m_p.c = (temp & 1) != 0;
      m_p.z = (temp & 2) != 0;
      m_p.i = (temp & 4) != 0;
      m_p.d = (temp & 8) != 0;
      m_p.v = (temp & 0x40) != 0;
      m_p.n = (temp & 0x80) != 0;
      m_pc = pull();
      m_pc |= (pull() << 8);
      PollTime(6);
      m_nmilock = 0;
      break;

    case 0x41: /* EOR (,x) */
      temp = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      addr = ReadMem(temp) | (ReadMem((temp + 1) & 0xFF) << 8);
      m_a ^= ReadMem(addr);
      setzn(m_a);
      PollTime(6);
      break;

    case 0x45: /* EOR zp */
      addr = ReadMem(m_pc);
      m_pc++;
      m_a ^= ReadMem(addr);
      setzn(m_a);
      PollTime(3);
      break;

    case 0x46: /* LSR zp */
      addr = ReadMem(m_pc);
      m_pc++;
      temp = ReadMem(addr);
      m_p.c = (temp & 1) != 0;
      temp >>= 1;
      setzn(temp);
      WriteMem(addr, temp);
      PollTime(5);
      break;

    case 0x48: /* PHA */
      push(m_a);
      PollTime(3);
      break;

    case 0x49: /* EOR imm */
      m_a ^= ReadMem(m_pc);
      m_pc++;
      setzn(m_a);
      PollTime(2);
      break;

    case 0x4A: /* LSR A */
      m_p.c = (m_a & 1) != 0;
      m_a >>= 1;
      setzn(m_a);
      PollTime(2);
      break;

    case 0x4C: /* JMP abs */
      addr = getw();
      m_pc = addr;
      PollTime(3);
      break;

    case 0x4D: /* EOR abs */
      addr = getw();
      m_a ^= ReadMem(addr);
      setzn(m_a);
      PollTime(4);
      break;

    case 0x4E: /* LSR abs */
      addr = getw();
      PollTime(4);
      temp = ReadMem(addr);
      PollTime(1);
      WriteMem(addr, temp);
      PollTime(1);
      m_p.c = (temp & 1) != 0;
      temp >>= 1;
      setzn(temp);
      WriteMem(addr, temp);
      PollTime(6);
      break;

    case 0x50: /* BVC */
      offset = (int8_t)ReadMem(m_pc);
      m_pc++;
      temp = 2;
      if (!m_p.v)
      {
        temp++;
        if ((m_pc & 0xFF00) ^ ((m_pc + offset) & 0xFF00))
          temp++;
        m_pc += offset;
      }
      PollTime(temp);
      break;

    case 0x51: /* EOR (),y */
      temp = ReadMem(m_pc);
      m_pc++;
      addr = ReadMem(temp) | (ReadMem((temp + 1) & 0xFF) << 8);
      if ((addr & 0xFF00) ^ ((addr + m_y) & 0xFF00))
        PollTime(1);
      m_a ^= ReadMem(addr + m_y);
      setzn(m_a);
      PollTime(5);
      break;

    case 0x55: /* EOR zp,x */
      addr = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      m_a ^= ReadMem(addr);
      setzn(m_a);
      PollTime(3);
      break;

    case 0x56: /* LSR zp,x */
      addr = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      temp = ReadMem(addr);
      m_p.c = (temp & 1) != 0;
      temp >>= 1;
      setzn(temp);
      WriteMem(addr, temp);
      PollTime(5);
      break;

    case 0x58: /* CLI */
      m_p.i = 0;
      m_skipint = 1;
      PollTime(2);
      break;

    case 0x59: /* EOR abs,y */
      addr = getw();
      if ((addr & 0xFF00) ^ ((addr + m_y) & 0xFF00))
        PollTime(1);
      m_a ^= ReadMem(addr + m_y);
      setzn(m_a);
      PollTime(4);
      break;

    case 0x5D: /* EOR abs,x */
      addr = getw();
      if ((addr & 0xFF00) ^ ((addr + m_x) & 0xFF00))
        PollTime(1);
      addr += m_x;
      m_a ^= ReadMem(addr);
      setzn(m_a);
      PollTime(4);
      break;

    case 0x5E: /* LSR abs,x */
      addr = getw();
      addr += m_x;
      temp = ReadMem(addr);
      m_p.c = (temp & 1) != 0;
      temp >>= 1;
      WriteMem(addr, temp);
      setzn(temp);
      PollTime(7);
      break;

    case 0x60: /* RTS */
      m_pc = pull();
      m_pc |= (pull() << 8);
      m_pc++;
      PollTime(6);
      break;

    case 0x61: /* ADC (,x) */
      temp = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      addr = ReadMem(temp) | (ReadMem((temp + 1) & 0xFF) << 8);
      temp = ReadMem(addr);
      ADC(temp);
      PollTime(6);
      break;

    case 0x65: /* ADC zp */
      addr = ReadMem(m_pc);
      m_pc++;
      temp = ReadMem(addr);
      ADC(temp);
      PollTime(3);
      break;

    case 0x66: /* ROR zp */
      addr = ReadMem(m_pc);
      m_pc++;
      temp = ReadMem(addr);
      tempi = m_p.c;
      m_p.c = (temp & 1) != 0;
      temp >>= 1;
      if (tempi)
        temp |= 0x80;
      setzn(temp);
      WriteMem(addr, temp);
      PollTime(5);
      break;

    case 0x68: /* PLA */
      m_a = pull();
      setzn(m_a);
      PollTime(4);
      break;

    case 0x69: /* ADC imm */
      temp = ReadMem(m_pc);
      m_pc++;
      ADC(temp);
      PollTime(2);
      break;

    case 0x6A: /* ROR A */
      tempi = m_p.c;
      m_p.c = (m_a & 1) != 0;
      m_a >>= 1;
      if (tempi)
        m_a |= 0x80;
      setzn(m_a);
      PollTime(2);
      break;

    case 0x6C: /* JMP () */
      addr = getw();
      if ((addr & 0xFF) == 0xFF)
        m_pc = ReadMem(addr) | (ReadMem(addr - 0xFF) << 8);
      else
        m_pc = ReadMem(addr) | (ReadMem(addr + 1) << 8);
      PollTime(5);
      break;

    case 0x6D: /* ADC abs */
      addr = getw();
      temp = ReadMem(addr);
      ADC(temp);
      PollTime(4);
      break;

    case 0x6E: /* ROR abs */
      addr = getw();
      PollTime(4);
      temp = ReadMem(addr);
      PollTime(1);
      WriteMem(addr, temp);
      PollTime(1);
      tempi = m_p.c;
      m_p.c = (temp & 1) != 0;
      temp >>= 1;
      if (tempi)
        temp |= 0x80;
      setzn(temp);
      WriteMem(addr, temp);
      break;

    case 0x70: /* BVS */
      offset = (int8_t)ReadMem(m_pc);
      m_pc++;
      temp = 2;
      if (m_p.v)
      {
        temp++;
        if ((m_pc & 0xFF00) ^ ((m_pc + offset) & 0xFF00))
          temp++;
        m_pc += offset;
      }
      PollTime(temp);
      break;

    case 0x71: /* ADC (),y */
      temp = ReadMem(m_pc);
      m_pc++;
      addr = ReadMem(temp) | (ReadMem((temp + 1) & 0xFF) << 8);
      if ((addr & 0xFF00) ^ ((addr + m_y) & 0xFF00))
        PollTime(1);
      temp = ReadMem(addr + m_y);
      ADC(temp);
      PollTime(5);
      break;

    case 0x75: /* ADC zp,x */
      addr = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      temp = ReadMem(addr);
      ADC(temp);
      PollTime(4);
      break;

    case 0x76: /* ROR zp,x */
      addr = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      temp = ReadMem(addr);
      tempi = m_p.c;
      m_p.c = (temp & 1) != 0;
      temp >>= 1;
      if (tempi)
        temp |= 0x80;
      setzn(temp);
      WriteMem(addr, temp);
      PollTime(5);
      break;

    case 0x78: /* SEI */
      m_p.i = 1;
      PollTime(2);
      break;

    case 0x79: /* ADC abs,y */
      addr = getw();
      if ((addr & 0xFF00) ^ ((addr + m_y) & 0xFF00))
        PollTime(1);
      temp = ReadMem(addr + m_y);
      ADC(temp);
      PollTime(4);
      break;

    case 0x7D: /* ADC abs,x */
      addr = getw();
      if ((addr & 0xFF00) ^ ((addr + m_x) & 0xFF00))
        PollTime(1);
      addr += m_x;
      temp = ReadMem(addr);
      ADC(temp);
      PollTime(4);
      break;

    case 0x7E: /* ROR abs,x */
      addr = getw();
      addr += m_x;
      temp = ReadMem(addr);
      tempi = m_p.c;
      m_p.c = (temp & 1) != 0;
      temp >>= 1;
      if (tempi)
        temp |= 0x80;
      WriteMem(addr, temp);
      setzn(temp);
      PollTime(7);
      break;

    case 0x81: /* STA (,x) */
      temp = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      addr = ReadMem(temp) | (ReadMem((temp + 1) & 0xFF) << 8);
      WriteMem(addr, m_a);
      PollTime(6);
      break;

    case 0x84: /* STY zp */
      addr = ReadMem(m_pc);
      m_pc++;
      WriteMem(addr, m_y);
      PollTime(3);
      break;

    case 0x85: /* STA zp */
      addr = ReadMem(m_pc);
      m_pc++;
      WriteMem(addr, m_a);
      PollTime(3);
      break;

    case 0x86: /* STX zp */
      addr = ReadMem(m_pc);
      m_pc++;
      WriteMem(addr, m_x);
      PollTime(3);
      break;

    case 0x88: /* DEY */
      m_y = (m_y - 1) & 0xFF;
      setzn(m_y);
      PollTime(2);
      break;

    case 0x8A: /* TXA */
      m_a = m_x;
      setzn(m_a);
      PollTime(2);
      break;

    case 0x8C: /* STY abs */
      addr = getw();
      PollTime(3);
      WriteMem(addr, m_y);
      PollTime(1);
      break;

    case 0x8D: /* STA abs */
      addr = getw();
      PollTime(3);
      WriteMem(addr, m_a);
      PollTime(1);
      break;

    case 0x8E: /* STX abs */
      addr = getw();
      PollTime(3);
      WriteMem(addr, m_x);
      PollTime(1);
      break;

    case 0x90: /* BCC */
      offset = (int8_t)ReadMem(m_pc);
      m_pc++;
      temp = 2;
      if (!m_p.c)
      {
        temp++;
        if ((m_pc & 0xFF00) ^ ((m_pc + offset) & 0xFF00))
          temp++;
        m_pc += offset;
      }
      PollTime(temp);
      break;

    case 0x91: /* STA (),y */
      temp = ReadMem(m_pc);
      m_pc++;
      addr = ReadMem(temp) | (ReadMem((temp + 1) & 0xFF) << 8);
      WriteMem(addr + m_y, m_a);
      PollTime(6);
      break;

    case 0x94: /* STY zp,x */
      addr = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      WriteMem(addr, m_y);
      PollTime(4);
      break;

    case 0x95: /* STA zp,x */
      addr = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      WriteMem(addr, m_a);
      PollTime(4);
      break;

    case 0x96: /* STX zp,y */
      addr = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      WriteMem(addr, m_x);
      PollTime(4);
      break;

    case 0x98: /* TYA */
      m_a = m_y;
      setzn(m_a);
      PollTime(2);
      break;

    case 0x99: /* STA abs,y */
      addr = getw();
      PollTime(4);
      WriteMem(addr + m_y, m_a);
      PollTime(1);
      break;

    case 0x9A: /* TXS */
      m_s = m_x;
      PollTime(2);
      break;

    case 0x9D: /* STA abs,x */
      addr = getw();
      PollTime(4);
      WriteMem(addr + m_x, m_a);
      PollTime(1);
      break;

    case 0xA0: /* LDY imm */
      m_y = ReadMem(m_pc);
      m_pc++;
      setzn(m_y);
      PollTime(2);
      break;

    case 0xA1: /* LDA (,x) */
      temp = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      addr = ReadMem(temp) | (ReadMem((temp + 1) & 0xFF) << 8);
      m_a = ReadMem(addr);
      setzn(m_a);
      PollTime(6);
      break;

    case 0xA2: /* LDX imm */
      m_x = ReadMem(m_pc);
      m_pc++;
      setzn(m_x);
      PollTime(2);
      break;

    case 0xA4: /* LDY zp */
      addr = ReadMem(m_pc);
      m_pc++;
      m_y = ReadMem(addr);
      setzn(m_y);
      PollTime(3);
      break;

    case 0xA5: /* LDA zp */
      addr = ReadMem(m_pc);
      m_pc++;
      m_a = ReadMem(addr);
      setzn(m_a);
      PollTime(3);
      break;

    case 0xA6: /* LDX zp */
      addr = ReadMem(m_pc);
      m_pc++;
      m_x = ReadMem(addr);
      setzn(m_x);
      PollTime(3);
      break;

    case 0xA8: /* TAY */
      m_y = m_a;
      setzn(m_y);
      PollTime(2);
      break;

    case 0xA9: /* LDA imm */
      m_a = ReadMem(m_pc);
      m_pc++;
      setzn(m_a);
      PollTime(2);
      break;

    case 0xAA: /* TAX */
      m_x = m_a;
      setzn(m_x);
      PollTime(2);
      break;

    case 0xAC: /* LDY abs */
      addr = getw();
      PollTime(3);
      m_y = ReadMem(addr);
      setzn(m_y);
      PollTime(1);
      break;

    case 0xAD: /* LDA abs */
      addr = getw();
      PollTime(3);
      m_a = ReadMem(addr);
      setzn(m_a);
      PollTime(1);
      break;

    case 0xAE: /* LDX abs */
      addr = getw();
      PollTime(3);
      m_x = ReadMem(addr);
      setzn(m_x);
      PollTime(1);
      break;

    case 0xB0: /* BCS */
      offset = (int8_t)ReadMem(m_pc);
      m_pc++;
      temp = 2;
      if (m_p.c)
      {
        temp++;
        if ((m_pc & 0xFF00) ^ ((m_pc + offset) & 0xFF00))
          temp++;
        m_pc += offset;
      }
      PollTime(temp);
      break;

    case 0xB1: /* LDA (),y */
      temp = ReadMem(m_pc);
      m_pc++;
      addr = ReadMem(temp) | (ReadMem((temp + 1) & 0xFF) << 8);
      if ((addr & 0xFF00) ^ ((addr + m_y) & 0xFF00))
        PollTime(1);
      m_a = ReadMem(addr + m_y);
      setzn(m_a);
      PollTime(5);
      break;

    case 0xB4: /* LDY zp,x */
      addr = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      m_y = ReadMem(addr);
      setzn(m_y);
      PollTime(3);
      break;

    case 0xB5: /* LDA zp,x */
      addr = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      m_a = ReadMem(addr);
      setzn(m_a);
      PollTime(3);
      break;

    case 0xB6: /* LDX zp,y */
      addr = (ReadMem(m_pc) + m_y) & 0xFF;
      m_pc++;
      m_x = ReadMem(addr);
      setzn(m_x);
      PollTime(3);
      break;

    case 0xB8: /* CLV */
      m_p.v = 0;
      PollTime(2);
      break;

    case 0xB9: /* LDA abs,y */
      addr = getw();
      PollTime(3);
      if ((addr & 0xFF00) ^ ((addr + m_y) & 0xFF00))
        PollTime(1);
      m_a = ReadMem(addr + m_y);
      setzn(m_a);
      PollTime(1);
      break;

    case 0xBA: /* TSX */
      m_x = m_s;
      setzn(m_x);
      PollTime(2);
      break;

    case 0xBC: /* LDY abs,x */
      addr = getw();
      if ((addr & 0xFF00) ^ ((addr + m_x) & 0xFF00))
        PollTime(1);
      m_y = ReadMem(addr + m_x);
      setzn(m_y);
      PollTime(4);
      break;

    case 0xBD: /* LDA abs,x */
      addr = getw();
      if ((addr & 0xFF00) ^ ((addr + m_x) & 0xFF00))
        PollTime(1);
      m_a = ReadMem(addr + m_x);
      setzn(m_a);
      PollTime(4);
      break;

    case 0xBE: /* LDX abs,y */
      addr = getw();
      if ((addr & 0xFF00) ^ ((addr + m_y) & 0xFF00))
        PollTime(1);
      m_x = ReadMem(addr + m_y);
      setzn(m_x);
      PollTime(4);
      break;

    case 0xC0: /* CPY imm */
      temp = ReadMem(m_pc);
      m_pc++;
      setzn((uint8_t)(m_y - temp));
      m_p.c = (m_y >= temp);
      PollTime(2);
      break;

    case 0xC1: /* CMP (,x) */
      temp = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      addr = ReadMem(temp) | (ReadMem((temp + 1) & 0xFF) << 8);
      temp = ReadMem(addr);
      setzn((uint8_t)(m_a - temp));
      m_p.c = (m_a >= temp);
      PollTime(6);
      break;

    case 0xC4: /* CPY zp */
      addr = ReadMem(m_pc);
      m_pc++;
      temp = ReadMem(addr);
      setzn((uint8_t)(m_y - temp));
      m_p.c = (m_y >= temp);
      PollTime(3);
      break;

    case 0xC5: /* CMP zp */
      addr = ReadMem(m_pc);
      m_pc++;
      temp = ReadMem(addr);
      setzn((uint8_t)(m_a - temp));
      m_p.c = (m_a >= temp);
      PollTime(3);
      break;

    case 0xC6: /* DEC zp */
      addr = ReadMem(m_pc);
      m_pc++;
      temp = (ReadMem(addr) - 1) & 0xFF;
      WriteMem(addr, temp);
      setzn(temp);
      PollTime(5);
      break;

    case 0xC8: /* INY */
      m_y = (m_y + 1) & 0xFF;
      setzn(m_y);
      PollTime(2);
      break;

    case 0xC9: /* CMP imm */
      temp = ReadMem(m_pc);
      m_pc++;
      setzn((uint8_t)(m_a - temp));
      m_p.c = (m_a >= temp);
      PollTime(2);
      break;

    case 0xCA: /* DEX */
      m_x = (m_x - 1) & 0xFF;
      setzn(m_x);
      PollTime(2);
      break;

    case 0xCC: /* CPY abs */
      addr = getw();
      temp = ReadMem(addr);
      setzn((uint8_t)(m_y - temp));
      m_p.c = (m_y >= temp);
      PollTime(4);
      break;

    case 0xCD: /* CMP abs */
      addr = getw();
      temp = ReadMem(addr);
      setzn((uint8_t)(m_a - temp));
      m_p.c = (m_a >= temp);
      PollTime(4);
      break;

    case 0xCE: /* DEC abs */
      addr = getw();
      PollTime(4);
      temp = (ReadMem(addr) - 1) & 0xFF;
      PollTime(1);
      WriteMem(addr, (temp + 1) & 0xFF);
      PollTime(1);
      WriteMem(addr, temp);
      setzn(temp);
      break;

    case 0xD0: /* BNE */
      offset = (int8_t)ReadMem(m_pc);
      m_pc++;
      temp = 2;
      if (!m_p.z)
      {
        temp++;
        if ((m_pc & 0xFF00) ^ ((m_pc + offset) & 0xFF00))
          temp++;
        m_pc += offset;
      }
      PollTime(temp);
      break;

    case 0xD1: /* CMP (),y */
      temp = ReadMem(m_pc);
      m_pc++;
      addr = ReadMem(temp) | (ReadMem((temp + 1) & 0xFF) << 8);
      if ((addr & 0xFF00) ^ ((addr + m_y) & 0xFF00))
        PollTime(1);
      temp = ReadMem(addr + m_y);
      setzn((uint8_t)(m_a - temp));
      m_p.c = (m_a >= temp);
      PollTime(5);
      break;

    case 0xD5: /* CMP zp,x */
      addr = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      temp = ReadMem(addr);
      setzn((uint8_t)(m_a - temp));
      m_p.c = (m_a >= temp);
      PollTime(3);
      break;

    case 0xD6: /* DEC zp,x */
      addr = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      temp = (ReadMem(addr) - 1) & 0xFF;
      WriteMem(addr, temp);
      setzn(temp);
      PollTime(5);
      break;

    case 0xD8: /* CLD */
      m_p.d = 0;
      PollTime(2);
      break;

    case 0xD9: /* CMP abs,y */
      addr = getw();
      if ((addr & 0xFF00) ^ ((addr + m_y) & 0xFF00))
        PollTime(1);
      temp = ReadMem(addr + m_y);
      setzn((uint8_t)(m_a - temp));
      m_p.c = (m_a >= temp);
      PollTime(4);
      break;

    case 0xDD: /* CMP abs,x */
      addr = getw();
      if ((addr & 0xFF00) ^ ((addr + m_x) & 0xFF00))
        PollTime(1);
      temp = ReadMem(addr + m_x);
      setzn((uint8_t)(m_a - temp));
      m_p.c = (m_a >= temp);
      PollTime(4);
      break;

    case 0xDE: /* DEC abs,x */
      addr = getw();
      addr += m_x;
      temp = (ReadMem(addr) - 1) & 0xFF;
      WriteMem(addr, temp);
      setzn(temp);
      PollTime(6);
      break;

    case 0xE0: /* CPX imm */
      temp = ReadMem(m_pc);
      m_pc++;
      setzn((uint8_t)(m_x - temp));
      m_p.c = (m_x >= temp);
      PollTime(3);
      break;

    case 0xE1: /* SBC (,x) */
      temp = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      addr = ReadMem(temp) | (ReadMem((temp + 1) & 0xFF) << 8);
      temp = ReadMem(addr);
      SBC(temp);
      PollTime(6);
      break;

    case 0xE4: /* CPX zp */
      addr = ReadMem(m_pc);
      m_pc++;
      temp = ReadMem(addr);
      setzn((uint8_t)(m_x - temp));
      m_p.c = (m_x >= temp);
      PollTime(3);
      break;

    case 0xE5: /* SBC zp */
      addr = ReadMem(m_pc);
      m_pc++;
      temp = ReadMem(addr);
      SBC(temp);
      PollTime(3);
      break;

    case 0xE6: /* INC zp */
      addr = ReadMem(m_pc);
      m_pc++;
      temp = (ReadMem(addr) + 1) & 0xFF;
      WriteMem(addr, temp);
      setzn(temp);
      PollTime(5);
      break;

    case 0xE8: /* INX */
      m_x = (m_x + 1) & 0xFF;
      setzn(m_x);
      PollTime(2);
      break;

    case 0xE9: /* SBC imm */
      temp = ReadMem(m_pc);
      m_pc++;
      SBC(temp);
      PollTime(2);
      break;

    case 0xEA: /* NOP */
      PollTime(2);
      break;

    case 0xEC: /* CPX abs */
      addr = getw();
      temp = ReadMem(addr);
      setzn((uint8_t)(m_x - temp));
      m_p.c = (m_x >= temp);
      PollTime(3);
      break;

    case 0xED: /* SBC abs */
      addr = getw();
      temp = ReadMem(addr);
      SBC(temp);
      PollTime(4);
      break;

    case 0xEE: /* INC abs */
      addr = getw();
      PollTime(4);
      temp = (ReadMem(addr) + 1) & 0xFF;
      PollTime(1);
      WriteMem(addr, (temp - 1) & 0xFF);
      PollTime(1);
      WriteMem(addr, temp);
      setzn(temp);
      break;

    case 0xF0: /* BEQ */
      offset = (int8_t)ReadMem(m_pc);
      m_pc++;
      temp = 2;
      if (m_p.z)
      {
        temp++;
        if ((m_pc & 0xFF00) ^ ((m_pc + offset) & 0xFF00))
          temp++;
        m_pc += offset;
      }
      PollTime(temp);
      break;

    case 0xF1: /* SBC (),y */
      temp = ReadMem(m_pc);
      m_pc++;
      addr = ReadMem(temp) | (ReadMem((temp + 1) & 0xFF) << 8);
      if ((addr & 0xFF00) ^ ((addr + m_y) & 0xFF00))
        PollTime(1);
      temp = ReadMem(addr + m_y);
      SBC(temp);
      PollTime(5);
      break;

    case 0xF5: /* SBC zp,x */
      addr = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      temp = ReadMem(addr);
      SBC(temp);
      PollTime(3);
      break;

    case 0xF6: /* INC zp,x */
      addr = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      temp = (ReadMem(addr) + 1) & 0xFF;
      WriteMem(addr, temp);
      setzn(temp);
      PollTime(5);
      break;

    case 0xF8: /* SED */
      m_p.d = 1;
      PollTime(2);
      break;

    case 0xF9: /* SBC abs,y */
      addr = getw();
      if ((addr & 0xFF00) ^ ((addr + m_y) & 0xFF00))
        PollTime(1);
      temp = ReadMem(addr + m_y);
      SBC(temp);
      PollTime(4);
      break;

    case 0xFD: /* SBC abs,x */
      addr = getw();
      if ((addr & 0xFF00) ^ ((addr + m_x) & 0xFF00))
        PollTime(1);
      temp = ReadMem(addr + m_x);
      SBC(temp);
      PollTime(4);
      break;

    case 0xFE: /* INC abs,x */
      addr = getw();
      addr += m_x;
      temp = (ReadMem(addr) + 1) & 0xFF;
      WriteMem(addr, temp);
      setzn(temp);
      PollTime(6);
      break;

    /* --- Undocumented / Illegal Opcodes --- */
    case 0x04: /* NOP zp */
      addr = ReadMem(m_pc);
      m_pc++;
      PollTime(3);
      break;

    case 0xF4: /* NOP zpx */
      addr = ReadMem(m_pc);
      m_pc++;
      PollTime(4);
      break;

    case 0xA3: /* LAX (,y) */
      temp = (ReadMem(m_pc) + m_x) & 0xFF;
      m_pc++;
      addr = ReadMem(temp) | (ReadMem((temp + 1) & 0xFF) << 8);
      m_a = m_x = ReadMem(addr);
      setzn(m_a);
      PollTime(6);
      break;

    case 0x07: /* SLO zp */
      addr = ReadMem(m_pc);
      m_pc++;
      temp = ReadMem(addr);
      c = (temp & 0x80) != 0;
      temp = (temp << 1) & 0xFF;
      WriteMem(addr, temp);
      m_a |= temp;
      setzn(m_a);
      PollTime(5);
      break;

    case 0x23: /* RLA */
      break;

    case 0x2F: /* RLA abs */
      addr = getw();
      temp = ReadMem(addr);
      tempi = m_p.c;
      m_p.c = (temp & 0x80) != 0;
      temp <<= 1;
      if (tempi)
        temp |= 1;
      WriteMem(addr, temp);
      m_a &= temp;
      setzn(m_a);
      PollTime(6);
      break;

    case 0x4B: /* ASR */
      m_a &= ReadMem(m_pc);
      m_pc++;
      m_p.c = (m_a & 1) != 0;
      m_a >>= 1;
      setzn(m_a);
      PollTime(2);
      break;

    case 0x67: /* RRA zp */
      addr = ReadMem(m_pc);
      m_pc++;
      temp = ReadMem(addr);
      tempi = m_p.c;
      m_p.c = (temp & 1) != 0;
      temp >>= 1;
      if (tempi)
        temp |= 0x80;
      WriteMem(addr, temp);
      ADC(temp);
      PollTime(5);
      break;

    case 0x80: /* NOP imm */
      ReadMem(m_pc);
      m_pc++;
      PollTime(2);
      break;

    case 0x87: /* SAX zp */
      addr = ReadMem(m_pc);
      m_pc++;
      WriteMem(addr, m_a & m_x);
      PollTime(3);
      break;

    case 0x9C: /* SHY abs,x */
      addr = getw();
      WriteMem(addr + m_x, m_y & ((addr >> 8) + 1));
      PollTime(5);
      break;

    case 0xDA: /* NOP */
      PollTime(2);
      break;

    case 0xDC: /* NOP abs,x */
      addr = getw();
      if ((addr & 0xFF00) ^ ((addr + m_x) & 0xFF00))
        PollTime(1);
      ReadMem(addr + m_x);
      PollTime(4);
      break;

    default:
      switch (opcode & 0xF)
      {
      case 0xA:
        break;
      case 0x0:
      case 0x2:
      case 0x3:
      case 0x4:
      case 0x7:
      case 0x9:
      case 0xB:
        m_pc++;
        break;
      case 0xC:
      case 0xE:
      case 0xF:
        m_pc += 2;
        break;
      }
      break;
    }

    oldcyc -= m_cycles;

    if (m_pc == 0xC2CF || m_pc < 0x8000)
      m_tapeon = 0;
    if (m_pc == 0xFB8E)
      m_tapeon = 1;

    m_ins++;

    // ------------------------------------------------------------
    // NMI Check
    // ------------------------------------------------------------
    if (m_nmi && !m_oldnmi)
    {
      push(m_pc >> 8);
      push(m_pc & 0xFF);
      temp = 0x20;
      if (m_p.c)
        temp |= 1;
      if (m_p.z)
        temp |= 2;
      if (m_p.i)
        temp |= 4;
      if (m_p.d)
        temp |= 8;
      if (m_p.v)
        temp |= 0x40;
      if (m_p.n)
        temp |= 0x80;
      push(temp);
      m_pc = ReadMem(0xFFFA) | (ReadMem(0xFFFB) << 8);
      m_p.i = 1;
      PollTime(7);
      m_nmi = 0;
      m_nmilock = 1;
    }
    m_oldnmi = m_nmi;

    // ------------------------------------------------------------
    // IRQ Check
    // ------------------------------------------------------------
    /* if ((m_interrupt && !m_p.i && !m_skipint) || m_skipint == 2)
    {
      m_skipint = 0;
      push(m_pc >> 8);
      push(m_pc & 0xFF);
      temp = 0x20;
      if (m_p.c)
        temp |= 1;
      if (m_p.z)
        temp |= 2;
      if (m_p.i)
        temp |= 4;
      if (m_p.d)
        temp |= 8;
      if (m_p.v)
        temp |= 0x40;
      if (m_p.n)
        temp |= 0x80;
      push(temp);
      m_pc = ReadMem(0xFFFE) | (ReadMem(0xFFFF) << 8);
      m_p.i = 1;
      PollTime(7);
    } */
    // ------------------------------------------------------------
    // IRQ Check
    // ------------------------------------------------------------
    if ((m_interrupt && !m_p.i && !m_skipint) || m_skipint == 2)
    {
      // VIDEO CSS TRACE: meet of de echte CPU de timer-/GPIO-IRQ accepteert.
      // Begrensd tot eens per 8 frames om de emulatietiming niet te overspoelen.
      if (m_interrupt && !m_p.i &&
          m_nPaletteTraceFrame - m_nLastIrqTraceFrame >= 8)
      {
        CLogger::Get()->Write("VIDEO_CSS", LogNotice,
                              "IRQ accept core=%u pc=%04X line=%d cycles=%d IFR=%02X T1=%d",
                              m_nCoreId, m_pc, m_lns, m_totcyc, m_Via.GetIFR(), m_Via.GetT1C());
        m_nLastIrqTraceFrame = m_nPaletteTraceFrame;
      }

      // Debug: Detecteer IRQ halverwege het frame (bijv. binnen de zichtbare 192 scanlijnen)
      // We filteren op scanlijnen > 10 en < 192 om VBLANK/start-van-frame interrupts te negeren
      //  if (m_lns > 10 && m_lns < 192)
      //  {
      //    static u32 s_nLastLogFrame = 0;
      //    // Beperk logging tot maximaal eens per 30 frames om flooding over serial te voorkomen
      //    if (s_nFrameCounter - s_nLastLogFrame > 30)
      //    {
      //      s_nLastLogFrame = s_nFrameCounter;
      //      CLogger::Get()->Write("VIA_IRQ", LogNotice,
      //                            "Core %u: IRQ halverwege frame! Scanline: %d (Tekstrij: %d), PC: $%04X, IFR: $%02X",
      //                            m_nCoreId, (int)m_lns, (int)(m_lns / 12), (unsigned)m_pc, (unsigned)m_Via.GetIFR());
      //    }
      //  }

      m_skipint = 0;
      push(m_pc >> 8);
      push(m_pc & 0xFF);
      temp = 0x20;
      if (m_p.c)
        temp |= 1;
      if (m_p.z)
        temp |= 2;
      if (m_p.i)
        temp |= 4;
      if (m_p.d)
        temp |= 8;
      if (m_p.v)
        temp |= 0x40;
      if (m_p.n)
        temp |= 0x80;
      push(temp);
      m_pc = ReadMem(0xFFFE) | (ReadMem(0xFFFF) << 8);
      m_p.i = 1;
      PollTime(7);
    }
    if (m_interrupt && !m_p.i && m_skipint)
    {
      m_skipint = 2;
    }
      } // instruction loop for this halfline
    }   // two half-lines per raster line
  }

  u32 executedIns = m_ins - startIns;
  s_nInstructionCount += executedIns;
  s_nFrameCounter++;
  ++m_nPaletteTraceFrame;
}

// -----------------------------------------------------------------------------
// GPIO implementation (only compiled when USE_HW_GPIO == 1)
#if USE_HW_GPIO

// Bitmask van alle adreslijnen op de GPIO-bus:
// GPIO 0..3 (A0..A3), GPIO 5..11 (A5..A11), GPIO 13 (A4), GPIO 14 (A15)
static const uint32_t ADDR_PIN_MASK =
    (1 << 0) | (1 << 1) | (1 << 2) | (1 << 3) |
    (1 << 5) | (1 << 6) | (1 << 7) | (1 << 8) |
    (1 << 9) | (1 << 10) | (1 << 11) | (1 << 13) | (1 << 14);

static void GpioInitPins(void)
{
  // 1. Ruststand: R/W (GPIO 12) = Hoog (Read), RST (GPIO 19) = Laag, Adres = $0000 (veilig adres)
  write32(ARM_GPIO_GPSET0, (1 << 12));
  write32(ARM_GPIO_GPCLR0, (1 << 19) | ADDR_PIN_MASK);

  // 2. Functieselectie GPFSEL0:
  // GPIO 0..3 en 5..9 als Output (001). GPIO 4 als ALT0 (100 = GPCLK0)!
  uint32_t fsel0 = 0;
  for (int i = 0; i < 10; ++i)
  {
    if (i == PIN_PHI2)
      fsel0 |= (4 << (i * 3)); // 4 (binary 100) = ALT0 (GPCLK0) op GPIO 4
    else
      fsel0 |= (1 << (i * 3)); // 1 (binary 001) = Output
  }
  write32(GPIO_GPFSEL0, fsel0);

  // Start de 1 MHz hardware klok op GPIO 4 (GPCLK0)
  write32(ARM_CM_GP0CTL, ARM_CM_PASSWD | (1 << 5)); // KILL bit
  while (read32(ARM_CM_GP0CTL) & (1 << 7))
  {
  } // Wacht tot niet meer BUSY
  write32(ARM_CM_GP0DIV, ARM_CM_PASSWD | (19 << 12) | 819);        // 19.2 MHz / 19.2 = 1 MHz
  write32(ARM_CM_GP0CTL, ARM_CM_PASSWD | (1 << 9) | (1 << 4) | 1); // Start klok

  // 3. Functieselectie GPFSEL1 (GPIO 10 t/m 19)
  // Out (001): GPIO 10 (A10), 11 (A11), 12 (R/W), 13 (A4), 14 (A15), 19 (RST)
  // In  (000): GPIO 15 (RX), 16 (Man Reset), 17 (NMI), 18 (IRQ)
  uint32_t fsel1 = 0;
  fsel1 |= (1 << (0 * 3)); // GPIO 10 (A10)
  fsel1 |= (1 << (1 * 3)); // GPIO 11 (A11)
  fsel1 |= (1 << (2 * 3)); // GPIO 12 (R/W)
  fsel1 |= (1 << (3 * 3)); // GPIO 13 (A4)
  fsel1 |= (1 << (4 * 3)); // GPIO 14 (A15)
  fsel1 |= (1 << (9 * 3)); // GPIO 19 (RST)
  write32(GPIO_GPFSEL1, fsel1);

  // 4. Functieselectie GPFSEL2 (GPIO 20 t/m 27: D0 t/m D7 standaard als INPUT = 0)
  write32(GPIO_GPFSEL2, 0x00000000);

  // 5. Interne pull-ups voor active-low ingangen (GPIO 16, 17, 18)
  write32(ARM_GPIO_GPPUD, 2); // 2 = Pull-up
  for (volatile int i = 0; i < 150; i++)
  {
  }
  write32(ARM_GPIO_GPPUDCLK0, (1 << 16) | (1 << 17) | (1 << 18));
  for (volatile int i = 0; i < 150; i++)
  {
  }
  write32(ARM_GPIO_GPPUD, 0);
  write32(ARM_GPIO_GPPUDCLK0, 0);
}

static inline void GpioSetAddress(uint16_t addr)
{
  uint32_t pins = (addr & 0x000F); // A0..A3
  if (addr & (1 << 4))
    pins |= (1 << 13);     // A4 op GPIO 13
  pins |= (addr & 0x0FE0); // A5..A11 op GPIO 5..11
  if (addr & (1 << 15))
    pins |= (1 << 14); // A15 op GPIO 14

  write32(ARM_GPIO_GPSET0, pins);
  write32(ARM_GPIO_GPCLR0, (~pins) & ADDR_PIN_MASK);
}

static inline void GpioSetA15(int v)
{
  if (v)
    write32(ARM_GPIO_GPSET0, 1 << 14);
  else
    write32(ARM_GPIO_GPCLR0, 1 << 14);
}

static inline void GpioSetRW(int v)
{
  if (v)
    write32(ARM_GPIO_GPSET0, 1 << 12);
  else
    write32(ARM_GPIO_GPCLR0, 1 << 12);
}

static inline void GpioSetDataDirectionOut(void)
{
  // GPIO 20..27 op output (001 per pin)
  uint32_t val = read32(GPIO_GPFSEL2);
  val &= ~0x00FFFFFF;
  val |= 0x00924924;
  write32(GPIO_GPFSEL2, val);
}

static inline void GpioSetDataDirectionIn(void)
{
  // GPIO 20..27 op input (000 per pin)
  uint32_t val = read32(GPIO_GPFSEL2);
  val &= ~0x00FFFFFF;
  write32(GPIO_GPFSEL2, val);
}

static inline void GpioSetData(uint8_t val)
{
  uint32_t setMask = ((uint32_t)val) << 20;
  uint32_t clrMask = ((uint32_t)(~val & 0xFF)) << 20;

  write32(ARM_GPIO_GPSET0, setMask);
  write32(ARM_GPIO_GPCLR0, clrMask);
}

static inline uint8_t GpioReadData(void)
{
  return (uint8_t)((read32(ARM_GPIO_GPLEV0) >> 20) & 0xFF);
}

static void GpioSyncControlInputs(CAtomEmulator *pEmu)
{
  unsigned coreId = pEmu->GetCoreID(); // Zorg dat inline unsigned GetCoreId() const { return m_nCoreId; } in atomemulator.h staat
  unsigned hwOwner = __atomic_load_n(&nHardware, __ATOMIC_ACQUIRE);
  uint32_t levels = read32(ARM_GPIO_GPLEV0);

  // 1. Handmatige Reset op GPIO 16 geldt voor de momenteel actieve core
  if (coreId == CAtomRunner::m_nActiveCore)
  {
    static int s_nLastManReset = 1;
    int currentReset = (levels & (1 << 16)) ? 1 : 0;

    if (s_nLastManReset == 1 && currentReset == 0)
    {
      pEmu->Reset(); // Roept Reset() aan, wat ook direct nHardware vrijgeeft als deze core eigenaar was
    }
    s_nLastManReset = currentReset;
  }

  // 2. Externe /NMI (GPIO 17) en /IRQ (GPIO 18) gaan ALLEEN naar de core die de hardware geclaimd heeft
  if (hwOwner == coreId)
  {
    pEmu->SetNmi((!(levels & (1 << 17))) ? 1 : 0);
    pEmu->SetExternalIrq((!(levels & (1 << 18))) ? 1 : 0);
  }
  else
  {
    pEmu->SetExternalIrq(0);
  }
}

#endif // USE_HW_GPIO