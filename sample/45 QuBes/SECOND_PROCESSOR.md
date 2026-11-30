# BBC 6502 Second Processor

Core 0 retains the existing video/USB runner; core 1 runs the BBC Model B.
Core 2 runs the external 6502 Second Processor with separate 64 KB RAM.
Core 3 is unchanged. The existing disk path is unchanged.

## Implementation

- `bbc_tube.c`: four bidirectional Tube channels, 24-byte parasite-to-host
  R1 FIFO, R2/R4 latches, one/two-byte R3 handshakes, control bits, IRQ/NMI.
- Host registers: FEE0-FEFF, mirrored every eight bytes.
- Parasite registers: FEF8-FEFF. A Tube access removes the boot ROM overlay.
- Boot ROM is mirrored in F000-FFFF; writes go to underlying RAM.
- Boot runs at 187.5 kHz; normal execution runs at 3 MHz. Instruction cycle
  overshoot is carried between 1 ms timing slices.
- Tube transactions and a complete parasite instruction use an acquire/release
  lock. CPU state is owned by its own core. Parasite memory callbacks are
  separate from the host's global BBCCPU callbacks.
- Host reset/BREAK resets the Tube and requests a parasite reset. Core 2
  performs its own CPU reset. The P control bit holds the parasite in reset.
- Host Tube IRQ is combined with VIA/ACIA IRQ sources on core 1.

The existing OS 1.2, BASIC II and DFS 2.26 ROMs are used. DFS 2.26 provides
Tube host support, verified by the native boot test; DNFS is not additionally
required for this configuration. BASIC is copied into parasite RAM at 8000.
Hi-BASIC is not installed by this change.

Boot ROM provenance is recorded in `rom/tube6502-source.txt`.
Backups of edited original sources are in `backups/second-processor-*`.

## Build (WSL Ubuntu)

```sh
cd '/home/lbijn/circle/sample/45 QuBes'
make -j4 PREFIX=/opt/arm-gnu-toolchain/bin/aarch64-none-elf-
```

This builds kernel8.img locally. It does not copy, flash or upload anything.

## Internal tests (WSL Ubuntu)

```sh
bash tests/run_second_processor.sh
```

Requires GCC and pthreads. Builds a native executable with AddressSanitizer
and UndefinedBehaviorSanitizer. Covers channel transfers, FIFO order and
capacity, R3 two-byte mode, IRQ, 100000 concurrent round trips, real-ROM
host/parasite boot, BASIC transfer and BREAK/reboot. Leak detection is disabled
because the existing machine API has no full peripheral teardown.

The native integration test interleaves CPU instructions at a 2:3 cycle ratio;
the communication stress test uses simultaneous OS threads. These tests do
not run Circle's bare-metal multicore scheduler or validate HDMI, USB, SD-card
hardware, real-time pacing, or instruction-level bus timing on a Pi. The CPU
engine remains the existing instruction-level vrEmu6502 implementation.
No Pi has been accessed or uploaded to.

## BASIC screen, keyboard and disk test

Run `bash tests/run_tube_basic.sh` in WSL. The readable program is
`tests/tube_io.bas`. It is entered with press/release events in the actual
BBC keyboard matrix. Every echoed source line is checked. No MOS, BASIC,
Tube or DFS calls are replaced. The program executes in parasite BASIC RAM,
prints in MODE 7, waits for INPUT, checks HELLO42 (including repeated L),
then writes and reads 512 bytes using OPENOUT/BPUT/CLOSE and OPENIN/BGET.
The native fixture creates only `tests/build/tube-basic.ssd`, a new 80-track
SSD. It never opens the production SD image. Disk callbacks supply sectors
to the existing WD1770 controller and DFS ROM.

The fixture independently checks the resulting DFS catalogue entry and all
512 bytes on disk, checks screen RAM for the output markers, and captures
pixels from the same video rendering API used by Circle. Outputs are in
`tests/build/tube-basic.log`, `tube-basic.ssd` and `tube-basic.ppm`.

Observed result: KEYBOARD OK, DISK OK, DONE0; $.TUBETST length 512 at sector 2;
4 sector reads, 6 sector writes; 1,792,553 parasite instructions in BASIC;
2,561 non-black rendered pixels. Address/undefined-behavior checks passed.
The existing boot/BREAK/concurrent Tube suite and local ARM build also passed.

This test exposed a pre-existing VIA timer bug: m6522_timer_t.pip was 8 bits,
truncating the LOAD pipeline in bits 8-15. T1 then wrapped at 65536 instead
of reloading its programmed latch, slowing MOS keyboard scanning and losing
repeated keys. The pipeline is now 16 bits. `bash tests/run_via_timing.sh`
checks that a latch of 1000 gives repeated IRQs exactly 1002 clocks apart
(first IRQ at clock 1003; subsequent IRQs at 2005, 3007 and 4009).
Original header backed up under `backups/tube-basic-*`.

These are native emulator tests, not hardware tests of USB HID, FatFs/SD,
HDMI or Circle multicore scheduling on a Pi. No upload or deployment occurs.

## BASIC SAVE / LOAD across BREAK

Run `bash tests/run_tube_save_load.sh`. The program is
`tests/tube_save_load.bas`; the fixture reuses the real-ROM/keyboard/disk
helpers from `test_tube_basic.c` with its original main function disabled.

Verified sequence:

1. Type ten BASIC lines using the VIA keyboard. Capture the complete 288-byte
   tokenized program at parasite PAGE 0800 (spans two disk sectors).
2. Execute SAVE"TUBEPRO" through BASIC, Tube, host DFS and WD1770.
   Independently check the DFS catalogue: $.TUBEPRO, length 288, load 00800,
   first sector 2. Compare all saved bytes with the original parasite RAM.
3. Execute NEW and poison the old program body with A5 to exclude stale RAM.
   LOAD"TUBEPRO" must perform disk reads and restore all 288 bytes without
   any disk writes. RUN must print RESTORED PROGRAM OK55 and execute BASIC
   instructions on the parasite.
4. Issue BREAK, verify both CPUs return through the Tube boot banner to BASIC,
   and verify the parasite has acknowledged the new reset epoch.
5. Close and reopen the same saved SSD image without formatting or recreating
   it. NEW/poison again, LOAD and RUN again, with identical byte comparisons,
   disk-read checks, BASIC execution and screen-text assertions.

Result: all phases passed with AddressSanitizer and UndefinedBehaviorSanitizer.
Final disk counters: 8 sector reads and 4 sector writes. The loaded program
computes 1+2+...+10=55 both before and after BREAK. The framebuffer snapshot
contains the output (1198 non-black pixels).

Artifacts: `tests/build/tube-save-load.log`, `tube-save-load.ssd`, and
`tube-save-load.ppm`. Only the disposable fixture disk is written. No emulator
production code needed changing for this test, and no Pi was accessed.
