# 6522-, IRQ- en scanlinepaletdiagnose

Uitvoeren vanuit de projectmap:

```sh
python3 tests/test_irq_timing.py
```

De runner compileert de productie-`Exec6502()`, `PollTime()`,
`via6522.cpp`, `pia8255.cpp` en `AtomVideo.cpp` met host-g++,
warnings-as-errors en UndefinedBehaviorSanitizer. Alleen de hardwareframebuffer
is een fixture.

De test bevat een klein 6502-programma dat zelf T1 via de echte
memory-mapped VIA-registers start, daarna `CLI`/`NOP` uitvoert en
een IRQ-handler die PC3/CSS via de PIA omschakelt en T1 via `LDA $B804`
erkent. De productie-scanline-aanroep wordt op iedere lijn uitgevoerd met de echte
`CAtomVideo::RenderLine()`. De test controleert dat vóór de IRQ de
mode-15-pixel groen (index 1) is en op de eerste lijn na de handler wit/buff
(index 5). Dit meet samen CPU-instructiecycli, VIA-underflow/IRQ, PIA-CSS en
de werkelijke scanlinebuffer.

Daarnaast worden T1/T2, IFR/IER, timerlatches, free-run, PB7 en resetgrenzen
gecontroleerd voor latchwaarden 0, 1, 2, 255, 256 en 65535. De suite meldt
231 VIA/IRQ- en audiotimingcontroles. De audioklok controleert 1 MHz normaal
en 5 MHz in turbo. De CPU-geprogrammeerde test meet 49 cycli over acht
scanlijnbudgetten en controleert dat de palettepixel op lijn 6 wisselt. Een
ROM-test voert de echte resetcode en RDCH-toetsroutine
uit voor ASDF, A-Z, 0-9 en key-up.

Dit is een gerichte integratietest, geen bewijs dat elke 6502-opcode en elke
NMOS-busfase volledig cycle-accurate is. De huidige CPU blijft instructiegericht;
de test dekt specifiek de IRQ-grens van de gekozen T1-rasterwissel. Atomulator
is de referentie voor de per-instructie-cyclusboekhouding en IRQ-controle:
https://github.com/hoglet67/Atomulator/blob/master/src/6502.c

De VIA-IRQ-lijn wordt na VIA-registerreads/writes direct bijgewerkt, zodat een
IFR-acknowledge of IER-wijziging niet hoeft te wachten op een volgende PollTime().
Een externe GPIO-IRQ blijft actief wanneer de VIA zijn eigen IRQ wist. De
ROM-toetsenbordtest blijft onderdeel van dezelfde run.

De brede omzetting van `Exec6502()` naar buscyclusstappen is teruggedraaid
na de gemelde ASDF -> GUB@-regressie; de oude opcode-uitvoering is behouden.
Daarom gelden tests van die teruggedraaide CPU-versie niet als validatie van
de huidige CPU. De 6522/IRQ integratietest moet ook nog op de fysieke Raspberry
Pi worden uitgevoerd.

De gebouwde kernel bevat tijdelijk ook runtime-traceberichten met tag
`VIDEO_CSS`. Die markeren afzonderlijk `IRQ accept`, `PIA write`,
`raster` (met aantallen pixels in palettebank 0/2) en `present`
(F9 of quadrant). Writes/rasterovergangen zijn begrensd tot maximaal eens per
acht frames; bij presenteren wordt de eerste en daarna elke achtste CSS-wissel
gemeld. Als de echte game geen wissel laat zien, geven deze regels aan bij welke
stap die uitblijft.


## Quadrant-schaalregressie

Uitvoeren: python3 tests/test_quadrant_scaling.py

De runner compileert de echte GetQuadrantMetrics() en RenderCoreQuadrantDirect()
uit atom.cpp, met een geheugen-framebuffer en de echte kleuren uit AtomVideo.cpp.

De test vergelijkt na elke lijnwijziging de incrementele weergave met een
volledige redraw. Hij controleert 144 gevallen: zes framebufferformaten,
vier quadranten en de bronlijnen 0, 1, 17, 18, 190 en 191. Ook pitch-padding,
quadrantgrenzen, framebuffer-guards en een ongewijzigd frame worden gecontroleerd.

Voor de correctie faalde de eerste wijziging bij 2x vergroten: doellijn 1
bleef oud nadat bronlijn 0 was gewijzigd. De cache werd al na de eerste kopie
bijgewerkt en de volgende kopie werd daardoor overgeslagen. De veranderstatus
blijft nu geldig voor alle geschaalde kopieen van dezelfde bronlijn.

Deze correctie wijzigt geen mode-decoding, CPU-, toetsenbord- of IRQ-code.


## Fullscreen/F9-optimalisatie

Uitvoeren: python3 tests/test_fullscreen_rendering.py

De werkelijke fullscreen-renderers worden pixel voor pixel vergeleken met
de bewaarde oorspronkelijke scalar-renderers in fullscreen_reference.inc.
Er zijn 968 framevergelijkingen voor zes formaten (waaronder 1366x768 en
1360x768), vier cores, tekst/semigraphics/inversie, alle palette-indexen,
CSS-only wijzigingen, core-/modewissels, F9-layout, redraw-invalidatie,
kleinere/clippende framebuffers en framebuffer-padding/guards.

De pixeltests draaien met UndefinedBehaviorSanitizer. De host-benchmark
wordt apart zonder sanitizer gebouwd, met -O2. De gerapporteerde tijden
zijn host-renderkosten, geen meting van emulatiesnelheid op de Raspberry Pi.

Het beeld blijft 4x opgeschaald (1024x768) en behoudt de bestaande centering
en kleuren. Een lijn wordt eenmaal horizontaal uitgebreid in een uitgelijnde
RAM-buffer en daarna viermaal met memcpy gekopieerd. Dit ondersteunt ook de
oneven X-offset 171 op een framebuffer van 1366 pixels breed.

Tekst wordt per gewijzigde karakterrij getekend, inclusief CSS-veranderingen.
Grafiek wordt per gewijzigde bronlijn getekend. De randen worden alleen bij
een volledige redraw gewist. ClearEntireHDMIFrameBuffer maakt de fullscreen-cache ongeldig. De quadrant-cache
blijft gescheiden en een quadrant-invalidatie dwingt F9 niet tot een redraw.
