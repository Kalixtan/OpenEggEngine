# DrawList pixel comparisons

Generated: 2026-12-12 23:15 UTC

Exact RGB pixel match at 1920x1080 with MSAA and OpenEgg smoothing disabled.
Each scored case uses the same validated Mesa renderer for both engines.
The full-frame score includes background; neither score establishes complete engine parity.

| Scene | Result | Renderer | Full frame | Nonblack pixels | Interior nonblack | Excluded foreground | Unexplained differences |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| printArray explicit break and wrapped lines | FAIL | llvmpipe | 99.225936% | 80.031599% | 100.000000% | 22689 | 0 |
| text shadow, varied sizes and alignment | FAIL | llvmpipe | 99.603492% | 83.188157% | 100.000000% | 11215 | 20 |
| text shadow size +0.2 | FAIL | llvmpipe | 99.550106% | 85.022076% | 100.000000% | 12892 | 0 |
| text shadow size -0.2 | FAIL | llvmpipe | 99.759500% | 65.727441% | 100.000000% | 6957 | 0 |
| tutorial airborne traversal at tick 245 | UNVERIFIED | llvmpipe | — | — | — | — | — |
| tutorial traversal at tick 280 | UNVERIFIED | llvmpipe | — | — | — | — | — |
| static surface | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| static surface alpha | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| direct | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| transform | PASS | Intel | 99.984375% | 99.307958% | 100.000000% | 648 | 0 |
| rotate vector plus angle | PASS | Intel | 99.972270% | 99.601831% | 100.000000% | 1471 | 0 |
| transparent list ordering | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| transparent order reversed creation | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| called list survives release | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| colour lightness shift | FAIL | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 648 |
| colour lightness missing name | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| HSL numeric | FAIL | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 648 |
| HSL named colour | FAIL | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 648 |
| matrix changed after recording | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| colour reference changed after recording | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| textured shape | INVALID | Intel | 99.806809% | 84.513086% | 99.751910% | 5713 | 3905 |
| textured shape cleared | FAIL | Intel | 99.564863% | 64.896514% | 100.000000% | 10698 | 2141 |
| textured shape fixed UV | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| textured shape fixed edge UV | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| textured UV gradient | FAIL | Intel | 99.968750% | 99.653380% | 100.000000% | 166536 | 149 |
| textured UV gradient swapped | FAIL | Intel | 99.968750% | 99.653380% | 100.000000% | 166536 | 149 |
| textured UV gradient shifted | FAIL | Intel | 99.968750% | 99.653380% | 100.000000% | 166536 | 149 |
| textured UV gradient reversed | FAIL | Intel | 99.968750% | 99.653380% | 100.000000% | 166536 | 149 |
| gradient fixed half step | PASS | llvmpipe | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| gradient fixed below half | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| gradient fixed above half | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| flat colour half step | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| flat colour rounding | PASS | llvmpipe | 99.875000% | 98.963731% | 100.000000% | 5184 | 0 |
| interpolated named colours | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| interpolated missing colour | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| interpolated colour objects | FAIL | Intel | 90.984375% | 0.000000% | 0.000000% | 1296 | 186948 |
| interpolated object terminated name | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| interpolated object nonempty terminated name | PASS | llvmpipe | 99.906250% | 99.480519% | 100.000000% | 3888 | 0 |
| world | PASS | Intel | 99.980710% | 99.004975% | 100.000000% | 800 | 0 |
| matrix stack | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| attributes | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| attribute colour | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| attribute raw | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| culling invalid | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| culling modes | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| culling nested | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| depth test | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| depth test control | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| depth write | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| depth-only clear | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| depth clear permits farther draw | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| stencil clear | PASS | Intel | 100.000000% | 100.000000% | 100.000000% | 0 | 0 |
| stencil preserved control | PASS | Intel | 99.968750% | 99.968750% | 100.000000% | 1944 | 0 |
| depth write control | PASS | Intel | 99.953125% | 99.480069% | 100.000000% | 2268 | 0 |
| depth write shifted horizontally | PASS | Intel | 99.937500% | 99.306759% | 100.000000% | 3240 | 0 |
| depth write shifted vertically | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| depth no static | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| depth persistence | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| screenshot downsample (320x180) | UNVERIFIED | UNVERIFIED | UNVERIFIED | UNVERIFIED | UNVERIFIED | UNVERIFIED | UNVERIFIED |

Scores describe captured pixels, including black backgrounds; they do not measure engine coverage.
Interior excludes foreground pixels beside horizontal colour boundaries in the retail image.
This can hide real edge and geometry differences; raw foreground scores are reported separately.
Unexplained differences do not match the observed RPCS3 3:1 writeback model; zero is not proof of parity.
The textured-shape scene does not clear before repeated translucent draws;
its score is not a reliable parity measure because the engines may accumulate
different numbers of frames. The cleared case uses the same asset and draw
on both engines; it still fails and excludes many foreground pixels.
The screenshot check requires at least 99.4% full-frame and interior foreground match and no unexplained differences.
A case also fails if more than 10% of its foreground is excluded from the interior score.
Raw foreground below 99.4%: transform, textured shape, flat colour rounding, interpolated colour objects, world, depth write shifted horizontally.
Screenshot check below target or unscored: textured shape, textured UV gradient, textured UV gradient swapped, textured UV gradient shifted, textured UV gradient reversed, interpolated colour objects.
Unexplained differences require review: colour lightness shift, HSL numeric, HSL named colour, textured shape, textured UV gradient, textured UV gradient swapped, textured UV gradient shifted, textured UV gradient reversed, interpolated colour objects.
Unverified retail renderer: screenshot downsample.

Historical diagnostic notes below refer to earlier, unmatched host-renderer captures.
They are leads for recapture, not evidence of engine parity.
For the matched Intel textured-shape capture, 3,905 pixels differ from the
exact 3:1 writeback model; all 4,006 raw differences are within 7 channel
values of that model. This is diagnostic only and does not alter the score.
For colour lightness shift, a separate ±1 diagnostic accounted for 648 edge differences.
This diagnostic does not change the scores or prove the cause of those differences.

The textured shape fixed-UV control matches its foreground interior. The varying-UV
case still has unexplained differences; retail uses linear filtering for this source.
The retail vertex writer stores the five supplied floats in order.
The gradient control excludes most of its foreground from the interior score;
its raw foreground score remains the useful comparison.
A fixed interior region has matching red and blue values; green is one lower
on retail on four rows. Swapping red and green moves the error to red at
the same rows. A one-pixel shift moves the error with the quad; reversing
the gradient leaves retail lower. The exact cause remains unverified.
The old mismatched-renderer fixed-UV probes yielded retail green 229
and OpenEgg green 230. The matched-renderer half-step recapture is in the table.
The old untextured flat-colour control showed the same 229/230 difference.
Retail screenshot divisor 1 reads framebuffer bytes directly before PNG encoding;
the old four-colour control differed at 0.1. Its matched-renderer recapture is in the table.
Live PS3 draw-command data confirms the binary32 0.9 payload 3f666666;
the Vulkan diagnostic failed to initialize due to out-of-host-memory.
The four-colour trace confirms 0.1 as 3dcccccd; a temporary OpenEgg
vertex-uniform and fragment-varying shader did not change the result.
A candidate decompiled colour shader passes a varying without half conversion;
using OpenEgg’s existing varying shader did not change the flat-colour result.

The saved RPCS3 OpenGL texture-cache source contains a conditional linear
colour-buffer rescale on writeback. The native screenshot reader samples
every second horizontal buffer pixel. A 3:1 horizontal interpolation
diagnostic accounts for every difference in the direct, transform, world and
horizontally shifted depth scenes. These observations are consistent with a
writeback effect, but do not prove that RPCS3 took that rescale path in these
captures. The table uses the original pixels without that adjustment.
The saved source is `networking/agent-work/graphics-parity/rpcs3-0178b209-GLTextureCache.h`;
the screenshot-reader trace is `networking/agent-work/ghidra-draw-core-trace.log`
at `0x4ea6c`.

Earlier display captures lack matching renderer provenance and are unverified.

A separate aspect-ratio orthographic view probe, captured headlessly with
MSAA disabled on both sides, scored 99.947917% full-frame and 99.794450%
nonblack. Its 523,260 interior foreground pixels matched; 2,160 foreground
pixels were excluded, and all 1,080 raw differences fit the writeback model.
It is a single case and is not included in the generated table above.

## Tutorial capture (investigation)

At 1920×1080 with MSAA disabled, a screenshot at the 90th active tutorial
update matched 99.018326% of all pixels. The title matched 85.048485% and the
player area matched 91.563158%. Player and camera coordinates and the update
step matched at the precision logged. These captures do not establish equal
animation or GPU timing, and the full-frame score is dominated by the flat
background. Do not treat this as a parity pass.

Two consecutive retail screenshots in the same update differed in 6,538
pixels, all within the bottom four rows. The first contained the strip; the
second showed ground. The traced PS3 screenshot path reads the framebuffer
without waiting, consistent with an in-flight read/write race. The raw
comparison includes these pixels; its cause has not been isolated to hardware
or the emulator. The second image matched OpenEgg across the 211,200-pixel
ground region, though the images were captured in different runs. A separate
horizontal writeback diagnostic explains most text-edge differences within one
colour level, but does not prove those pixels correct.

After correcting PS3 animation asset selection, a new marker capture matched
99.110629% of the full frame and 94.963158% of the player area without masking.
The player area had 957 differences, all fitting the horizontal writeback
model exactly. Retail and OpenEgg reported the same spawn animation state,
frame and logical source dimensions at the marker. This single screenshot does
not verify the timing of its render pass; the full-frame score still includes
an unstable retail bottom strip. The earlier numbers above are pre-fix results.

A separate warmed retail capture accepted only after two consecutive screenshots
matched every pixel. Compared with the current OpenEgg marker capture, its raw
full-frame match was 99.345197%, player region 94.963158%, and ground region
100%. The captures came from separate runs; the stable retail capture did not
record animation or camera state, so this remains diagnostic rather than a
scene-wide pass.

The nonempty terminated-name case compares two COLOUR-payload forms against a normal string control. All three interior samples matched `(127, 204, 51)`; the result covers only the bounded `AB\0` payload. The unterminated object case reads beyond its known colour words and remains unverified as a deterministic contract.

A later gated capture recorded the spawn state, frame, logical dimensions,
player position and camera alongside the screenshots. These agree at logged
precision; the raw percentages above were unchanged. Two identical captures
and matching logged state still do not prove identical render timing.

The text-shadow-size probes compare static text at +0.2 and -0.2 on both
engines. Retail's native line builder expands glyph quads by the shadow value
times the scaled glyph dimensions. After implementing that behavior, the
positive case has 9,329 raw differences and the negative case 4,987; the
writeback diagnostic leaves zero unexplained in these captures. These
remain failures on exact pixels, and the excluded-edge score is not proof of
parity. The local zero-shadow tutorial capture is unchanged byte-for-byte.

A paired text scene with varied sizes and alignments exposed a right-aligned
`printArray` offset. Native `0x82580` builds the array text and calls the same
line helper as `print`; the single-line OpenEgg path now uses that helper's
measured-width rule. The scene improved from 20,981 to 8,222 raw pixel
differences; 20 remain outside the writeback diagnostic. Separate explicit-break and wrapped array captures are listed in the table.

A separate multiline `printArray` scene exercises explicit breaks and wrapping.
The PS3 helper uses 1.13 times the text scale for line spacing. It aligns
each line by glyph ink width; in its multiline path the final glyph is the
parser-added space. Matching those rules reduced the raw difference count
from 106,773 to 16,051. All remaining differences fit the diagnostic writeback
model; this does not establish exact parity. The separate Intel plain-print
control has 8,408 raw differences, including 2,106 outside that model.

The tutorial screenshot comparison is **UNVERIFIED**. A historic capture had
13,578 raw differing pixels, with 142 outside the optional writeback diagnostic;
that number is retained for context and is not a parity score. Another retail
capture passed the warmed-frame gate but omitted the title's final glyph, while
an independent display image taken later showed it. The two local captures were
byte-identical. The capture timing and missing-glyph cause remain unresolved, so
the existing gate alone does not establish a complete or synchronized frame.
The comparator now requires a separately verified, hash-checked title reference
and rejects a different title without masking pixels.

A separate test-only draw-phase barcode was visible in both tick-300 captures
and encoded draw count 299; the logged draw states agree within printed
precision. The unmasked exact frame match was **99.338204%** (13,723 differing
pixels), so it remains a failure. The optional writeback diagnostic leaves 143
other differences and is not a pass score. The barcode changes the scene and
does not prove the native player geometry was submitted in the same draw;
animation timing remains **UNVERIFIED**. An earlier tick-180 retail capture
lacked the barcode's final cells and was correctly rejected despite identical
warmed tickets. Captures and hashes are retained in the private test workspace.

Two separate tick-180 retail captures with an isolated RPCS3 configuration
that disables FIFO reordering passed the complete-barcode and title checks;
their raw RGB frames were identical. A default-setting capture lacked the
barcode endpoint. This is a limited reliability observation, not proof of GPU
synchronization or a replacement for the raw parity result above. The original
emulator configuration was not changed.

The tutorial traversal uses matching test-only scripted right and jump actions.
The current production build now lands on the retail update (266), but its
horizontal position first differs there by about 0.00214 world units, so no
pixel score is valid. An isolated, unintegrated TOI prototype reduces that first
difference to about 0.00003; 15 of 41 x samples still exceed the 0.00002
threshold. Both results use saved retail readings and do not exercise physical
controller input. The prototype is still experimental and does not establish
full physics parity.

## Controlled subpixel precision grid

Cleared static quads compare opaque and translucent colour, RGBA alpha and grayscale distance textures at matching 1920×1080 software settings, MSAA off. Retail and OpenEgg each passed a warmed screenshot stability check; all original pixels are counted. Model columns are diagnostic, not pass criteria. The 4,096-byte list version omitted the last retail cell; increasing the list to 32,768 bytes made it visible. This isolates a capacity-dependent test issue but does not establish the full native overflow contract.

Raw exact match. Model counts are diagnostic only; no pixels excluded.
| Scale | Offset px | Case | Raw match | Differing | Modelled ±1 | Other |
| --- | ---: | --- | ---: | ---: | ---: | ---: |
| 1 | 0 | opaque | 99.397886% | 196 | 196 | 0 |
| 1 | 0 | translucent | 99.397886% | 196 | 196 | 0 |
| 1 | 0 | rgba ramp | 99.698943% | 98 | 98 | 0 |
| 1 | 0 | distance | 96.086262% | 1274 | 1274 | 0 |
| 1 | 0.25 | opaque | 99.398244% | 194 | 194 | 0 |
| 1 | 0.25 | translucent | 99.398244% | 194 | 194 | 0 |
| 1 | 0.25 | rgba ramp | 99.699122% | 97 | 97 | 0 |
| 1 | 0.25 | distance | 96.088588% | 1261 | 1261 | 0 |
| 1 | 0.5 | opaque | 99.400161% | 194 | 194 | 0 |
| 1 | 0.5 | translucent | 99.400161% | 194 | 194 | 0 |
| 1 | 0.5 | rgba ramp | 99.700080% | 97 | 97 | 0 |
| 1 | 0.5 | distance | 96.101045% | 1261 | 1261 | 0 |
| 0.5 | 0 | opaque | 98.888889% | 96 | 96 | 0 |
| 0.5 | 0 | translucent | 98.888889% | 96 | 96 | 0 |
| 0.5 | 0 | rgba ramp | 75.555556% | 2112 | 2112 | 0 |
| 0.5 | 0 | distance | 91.666667% | 720 | 720 | 0 |
| 0.5 | 0.25 | opaque | 98.888889% | 96 | 96 | 0 |
| 0.5 | 0.25 | translucent | 98.888889% | 96 | 96 | 0 |
| 0.5 | 0.25 | rgba ramp | 77.222222% | 1968 | 1968 | 0 |
| 0.5 | 0.25 | distance | 91.111111% | 768 | 768 | 0 |
| 0.5 | 0.5 | opaque | 98.886364% | 98 | 98 | 0 |
| 0.5 | 0.5 | translucent | 98.886364% | 98 | 98 | 0 |
| 0.5 | 0.5 | rgba ramp | 75.500000% | 2156 | 2156 | 0 |
| 0.5 | 0.5 | distance | 91.090909% | 784 | 784 | 0 |
Equivalent captures at this marker do not prove parity at other sizes or frames.

A tick-245 airborne tutorial comparison passed the screenshot stability and
logged-state gates. Its raw full-frame match was 99.185812%, but the visible
player pose and position differ between the captures. Logged update state does
not synchronize the framebuffer, so the row is unverified and no pixel score
is used as a parity result. No pixels were masked.

Tutorial traversal landing: the saved input-driven test now resolves the
zero-mass ground contact on tick 266, matching retail's landing tick. The
player's X position still differs by about 0.00211 world units at that point,
so the screenshot gate does not score this scene as matched. The physics
change preserves all 8,889 previously matching readings in the existing
8,999-reading suite; 110 other readings remain mismatched.

The state-instrumented gate files for the earlier capture are currently
missing from the capture directory, so that run cannot be independently
rechecked. The earlier gated images without state markers remain available;
a fresh state-instrumented capture is required before treating the combined
state and pixel result as reproducible.

A newer update-180 capture retains the complete retail title and passes the
warmed-ticket check. Against OpenEgg it matches 99.364246% of raw pixels
(13,183 differ). Animation times overlap only at printed precision, and the
capture has not established that both images show the same rendered frame.
It remains UNVERIFIED; no pixels were excluded.

A movement and jump capture remains **UNVERIFIED**. With FIFO reordering disabled, the retail tick-245 screenshot carries draw marker 242. The local tick-245 screenshot carries marker 244 and is rejected. A separate local tick-243 screenshot carries marker 242, but its logged player position differs: retail (-495.958893, -84.258591), local (-496.061, -84.474). No pixel score is reported for either comparison. The input was injected through scripts, not the controller path; the marker also does not prove when player geometry was submitted.

A follow-up encodes draw-time position and jump timer into a visible marker. Both capture images decode to their own logged draw-242 state, but the encoded positions differ between engines, so the comparison remains **UNVERIFIED** with no pixel score. This confirms the marker itself carried the different logged states; it does not prove that native player geometry was submitted in that draw.

After moving the physics step after process updates, a fresh movement capture passes the draw-count, encoded-position and logged-state gates against the saved retail capture. Its raw, unmasked match is 99.188368% (16,830 pixels differ). This remains provisional: the markers do not prove the native player geometry was submitted in that draw. Separate paired probes match 16/16 update/postUpdate readings each for normal motion, a loading toggle and a queued pause toggle. Animation and audio phase ordering remains unverified.

The player renderer now reads Box2D velocity in the engine's millisecond units. It previously multiplied that velocity by 0.001, suppressing speed-dependent aura stretch. A test-only overlay fixes the jump particles' random inputs for both engines. At matching draw marker 242, player and particle states, the full unmasked comparison improved from 16,789 to 16,058 differing pixels (99.225598% exact). This is provisional: the overlay does not test retail RNG or prove native geometry submission timing. A zero-velocity A/B changes 1,480 pixels on retail and 1,314 on OpenEgg after the fix; both restore the original state before the next update. Local idle and spawn controls were unchanged, and all 13 shape API cases passed.

The player aura's stretch calculation now follows the retail PPC fused multiply-add order. Six arithmetic checks pass, including a one-ULP boundary, signed zero and NaN classification. A test-only half-speed, larger-radius capture retained the same 16,198 raw differing pixels; it does not prove the remaining rendering differences are fixed.

After removing implicit texture color-keying, the current build still boots the
tutorial in the headless smoke test. A fresh update-180 local capture against
the retained retail reference remains at 99.364246% raw match (13,183 pixels
differ). Animation timing and complete frame synchronization remain unverified.

A new tick-180 capture logs spawn timing relative to fixed baselines to retain
float precision. Retail reports -0.001343 ms relative to 1800 ms; OpenEgg
reports -0.00134277 ms. Both animation endpoint offsets are zero. The warmed
retail pair, title reference and draw-179 barcode pass; the full, unmasked
comparison is 99.338204% exact (13,723 pixels differ). The barcode is an
overlay and does not prove native player geometry was submitted in that draw.
This remains **UNVERIFIED** for full scene parity. The old coarse timer output
still triggers precision warnings in the comparator; the separate precise
markers support only this capture's measured state.

The frame gate previously rejected a retail log containing both a state marker
and screenshot-size marker. It now selects the state marker and still rejects
duplicates; all 10 frame-gate tests pass. The capture and comparison are saved
under `networking/agent-work/graphics-parity/captures/` as
`campaignTutorial-stable-074eseho` and `campaignTutorial-sync-74yppnm6`.

The tutorial capture now checks OpenEgg’s actual MSAA context log, and the
comparison checks the recorded retail resolution, MSAA, scaling and filtering
settings before scoring. Fourteen comparator tests pass, including rejection
of missing and conflicting MSAA reports. These checks do not establish frame
synchronization or rendering parity.

The comparator now rejects state values whose printed precision is too coarse,
instead of printing an unverified warning and exiting successfully. Optional
spawn-offset markers are checked against the matching capture tick, their
coarse values and the other engine. Fifteen comparator tests pass. Even when
metadata checks pass, matching metadata does not prove synchronized frames;
the comparator therefore returns status 2 for its diagnostic pixel output.

The offset comparison now runs even when the coarse printed values have
sufficient precision. A boundary test rejects offsets that differ beyond the
allowed tolerance despite matching coarse values; 17 comparator tests pass.
This strengthens the state gate but does not establish frame synchronization.
The draw-barcode wrapper now propagates that status as well; previously it
incorrectly exited successfully after the diagnostic. Sixteen comparator tests
pass, including the wrapper status check. A fresh OpenEgg capture after the
aspect-depth and palette changes (`campaignTutorial-sync-j5onpmt1`) still has
13,723 raw differences against `campaignTutorial-stable-074eseho`; its matching
draw barcode does not establish native geometry timing.
A capture after the line-width change (`campaignTutorial-sync-dh_l2r9x`) is
byte-identical to that local frame. The same comparator exits with status 2;
this confirms no change to the captured frame, not full scene parity.

Ghidra identifies `TextureDist_f` at 0x36bc5c and its shader descriptor at
0x42f358. The 432-byte program matches a cached RPCS3 fragment program outside
embedded uniform constants. Its decoded lower threshold adds a quarter of the
footprint to the midpoint before subtracting half the footprint; OpenEgg now
uses that operation order. A float32 boundary example changes coverage from
200 to 199 when rounded to eight bits. This arithmetic check is not a GPU test.
The local precision grid is byte-identical before and after the change; its
retail comparison still has 14,344 raw differing pixels. No tutorial pixel
improvement or complete shader parity is established by this change.

A headless 12-case shape grid includes the Music Shop button geometry from
the retail PS3 script: `VIDEOHELPER_DrawFilledRoundedRectCentered` with curve
0.5. Its native helper at `0x1acfa8` uses signed sine/cosine powers with
short-axis offsets. In the preliminary 1920×1080, MSAA-off capture, the Music
Shop cell has 260 raw differing pixels of 172,800 (99.849537% exact); all fit
the optional 3:1 horizontal diagnostic within one channel unit. Outline
cases differ more. With explicit `Video.setLineWidth(2.0)`, a sample horizontal
stroke is four pixels tall in an early single retail screenshot, one pixel in
a later warmed retail screenshot, and two pixels in OpenEgg. The retail runs
used different frame counts, FIFO settings and window backends, so the cause
of their difference is unverified. The warmed capture has identical second
and third tickets and checks all 12 cells and the donut interior and ring;
these checks do not prove full scene synchronization. Its Music Shop cell
still differs by 260 raw pixels, and its outline rectangle differs by 1,727.
All pixels remain in the comparison. Scripts and per-cell results are under
the ignored `networking/agent-work/graphics-parity/captures/shape-bulk-warm/`.
The corresponding FIFO-disabled run produced three identical tickets with the
donut cell empty. The completeness gate rejected this run: identical tickets
alone do not establish that the whole shape grid was rendered.

A subsequent FIFO-disabled capture at frame 90 passes the warmed-pair and
shape-completeness gates. Its RGB image is identical to the earlier warmed
FIFO-enabled frame-30 image; the Music Shop and outline-rectangle differences
remain 260 and 1,727 pixels respectively. This narrows the earlier capture
variance but does not prove frame synchronization or the cause of the edge
and line differences. All pixels are included. The capture and per-cell
comparison are in `networking/agent-work/graphics-parity/captures/shape-bulk-warm-fifo-frame90/`.

A width-4 control at frame 180 passed the same warmed and shape-completeness
gates with FIFO reordering disabled. Its entire retail RGB frame is identical
to the width-2 frame-90 capture, including the one-pixel horizontal rectangle
strokes. These observations do not establish the native line-width rule or
prove that every rendered frame is synchronized. The control is saved under
`networking/agent-work/graphics-parity/captures/shape-width4-frame180/`.

Further complete, warmed retail controls at width 1 in `init` and width 4
reapplied during every `preDraw` both produce RGB frames identical to the
width-4 `init` control. The latter excludes an init-only overwrite as the
explanation for this scene. PS3 Ghidra shows `VIDEOHELPER_DrawRect` uses
builder `0x1a9fa4`, which records five XYZ vertices and primitive `0x102`;
its low-byte table entry maps to RSX line strip, submitted by `0x30a278`.
OpenEgg also draws a line strip, but immediately passes `Video.setLineWidth`
to `glLineWidth`; the retail setter stores a state field. How that field
affects RSX state remains unverified, so these controls do not justify
changing line width globally. Native trace and controls are saved under
`networking/agent-work/ghidra-outline-shape-path.log` and
`networking/agent-work/graphics-parity/captures/shape-predraw4-frame180/`.

A further control reapplied width 20 on every preDraw. Its three retail
screenshots were identical, but the completeness gate rejected them because
some expected shapes were absent. It cannot establish line-width behavior;
the rejected capture and its inputs are retained under
`networking/agent-work/graphics-parity/captures/shape-predraw20-frame180/`.

The same per-draw width-20 scene was repeated at frame 300. Its three retail
screenshots match and pass the shape completeness gate. Its RGB frame is
byte-identical to the accepted per-draw width-4 control and the accepted
width-2 shape control. Thus widths 2, 4 and 20 produce identical pixels in
this scene; the native line-width state propagation is still untraced. The
accepted capture is `captures/shape-predraw20-frame300/`.

The setter at `0x52550` stores the value at `+0x8210`; an instruction scan found
only that store and initialization of the field, with no direct reader in the
executable. OpenEgg now stores the value without immediately changing the host
line width, and initializes the host rasterizer to one pixel. This follows the
observed DrawList behavior, but indirect reads of the native field are not
ruled out. Fresh local captures for requested widths 1, 2, 4 and 20 are
byte-identical, as are the retained retail controls. Against the saved retail
width-20 frame, each local capture has 7,454 raw differing pixels, down from
80,009 at width 20 before the change. The shape grid includes circles,
rectangles, rounded outlines and a thick line; frame synchronization and the
remaining pixel differences remain unverified. The reproducible local probe is
`networking/agent-work/graphics-parity/test_shape_line_state.py`.

A local diagnostic using the same shape scene and width 20 on every preDraw
differs from that retail image at 80,009 raw pixels. Changing only the local
test's requested width to 1 reduces that to 7,454 differing pixels. At three
sampled horizontal stroke positions, retail covers one row while the local
width-20 control covers 20 rows. This supports a line-width state difference
in this scene; it does not establish behavior for all native line draws.
RPCS3's RSX decoder initializes its line-width register to 1.0, but the game's
runtime register writes have not been traced. Both local captures and their
test-only scripts are saved under `shape-local20/` and `shape-local1/`.

The fractional-pixel line control is still incomplete: frame-180 and frame-300
retail captures omitted expected shapes and failed the completeness gate.
The visible outline strokes at nine sampled center columns matched OpenEgg's
rows across the tested offsets. This partial observation is not a parity
score and does not support applying a universal one-pixel vertical shift.

A separate integer-boundary probe also produced a stable but incomplete retail
frame. At the center columns of its two visible rectangles, the −0.25-pixel
case matches OpenEgg's stroke rows, while the exact integer-boundary case is
one row higher on retail. This supports investigating a rasterization tie; it
does not establish a general rule. No incomplete capture is scored. Probe and
observations: `networking/agent-work/graphics-parity/shape-integer-boundary.md`.

A focused follow-up uses one integer-boundary outlined rectangle and a later
independent filled marker. The retail capture passed the warmed-pair and both
shape completeness checks. Its horizontal strokes at the sampled center are
at y=809 and 944; OpenEgg's are at y=810 and 945. The unmasked 1920×1080
comparison differs in 2,288 pixels (99.889660% exact). This confirms the
sampled difference in this scene, but not a general line-raster rule or native
GPU synchronization. The earlier −0.25-pixel partial sample matched.
Capture scripts and inputs are under `networking/agent-work/graphics-parity/`
as `capture_shape_boundary_single*.py`; captures are under
`captures/shape-boundary-single/` and `captures/shape-boundary-single-local/`.
In a separate test-only control, the local scene was reflected vertically and
its screenshot flipped back. Its sampled horizontal strokes then agree with
retail at y=809 and 944, and the full-frame raw difference falls from 2,288 to
756 pixels. This supports a vertical rasterization-orientation effect in this
scene; it does not establish the PS3's RSX viewport state or justify changing
all rendering. The control is `capture_shape_boundary_reflected_local.py`.
The native viewport path provides further evidence for this orientation:
DrawList replay calls `0x30b050`, which computes viewport X scale as half its
width and Y scale as negative half its height, with both offsets at the
viewport center. `0x1e0b10` emits those values to RSX viewport registers
`0x0a20`–`0x0a3c`; Ghidra constants `0x30b040` and `0x30b044` are `+0.5`
and `-0.5`. RPCS3 converts those registers into a vertex scale/offset matrix.
This establishes the native viewport calculation, not that the host can flip
its framebuffer without affecting other passes. Trace logs are retained in
`networking/agent-work/ghidra-viewport-callers.log` and
`networking/agent-work/ghidra-viewport-constants.log`.

An isolated `LD_PRELOAD` experiment flips the UnitOrtho projection vertically,
flips screenshot rows back and reverses front-face winding. It makes no
production changes. The focused boundary scene's raw difference falls from
2,288 to 756 pixels; the twelve-shape grid falls from 7,454 to 5,616. Nine
sampled center-column rows in the previously incomplete fractional-position
retail frame agree with both the regular and flipped local captures. These
partial samples are not a retail parity score. For local culling modes 0, 1
and 2, the baseline and prototype have the same number of foreground pixels;
each full frame differs in 1,840 pixels. Matching counts do not prove culling
correctness. The experiment handles only UnitOrtho and screenshot readback;
runtime display, textures, static surfaces and depth transfer have not been
validated. Source and local tests are in
`networking/agent-work/shape-flip-prototype/`.
Extending that preload to all orthographic projections is not viable as-is:
the aspect control worsens from 1,080 to 210,924 differing pixels and the
world control from 400 to 64,240; both images are vertically reflected. A
depth-persistence control is unchanged at 648 differences, and the separately
gated textured precision-grid output is byte-identical locally (14,344 raw
retail differences). Frame synchronization remains unverified. Static
surface controls were inconclusive because their unmodified local baseline did
not match the retained retail setup. The preload corrects screenshot readback,
not the actual display, and does not track render-target orientation. A full
solution needs those pass and texture transitions traced before integration.
A revised isolated preload also flips matrices loaded by `glLoadMatrixf`:
the earlier version intercepted only `glOrtho`, missing the aspect and world
projections and leaving their static pass with a different orientation. With
the revised preload, the aspect and world controls retain their baseline raw
differences (1,080 and 400), the boundary-line control improves from 2,288 to
756, and the textured precision grid stays byte-identical to its baseline.
This experiment still flips screenshot readback rather than the displayed
frame and does not establish correct static-surface or depth behavior. In the
available static control, retail cleared to black while the local run used the
initialized scheme's `(240,227,221)` clear, so that pair is not comparable.
A follow-up test-only hook forces both local variants' static target clear to
black to match the retained retail control. Under that condition, baseline
and matrix-flipped local captures are byte-identical for the sampled aspect,
world, static-surface, static-depth and depth-persistence scenes; their raw
retail differences are respectively 1,080, 400, 648, 1,296 and 648 pixels.
The forced clear is a test fixture, not a production change. These controls do
not establish all texture/depth transfers, framebuffer orientation or display
correctness, and the retained retail frames lack a draw-time synchronization
proof. The local hook and runner are `shape-flip-prototype/static_black.c`
and `test_static_black.py` in the ignored workspace.
The matrix-flip preload was also run through the saved loading depth probes:
all seven retail visibility samples and all seven depth-order samples match.
The new local captures are `campaignTutorial-sync-u9cy793c` and
`campaignTutorial-sync-zu78m71h`; retained retail references are
`campaignTutorial-stable-xuv2nel1` and `campaignTutorial-stable-ghr4l0_u`.
These screenshot samples do not directly inspect depth-buffer contents or
establish display correctness.
With the test-only orientation and presentation preloads, a fresh tutorial
capture retained the same 13,723 raw differences against the saved retail
reference (99.338204%). A fresh same-build local baseline and the prototype
capture differ in seven pixels. Marker and metadata checks pass, but native
frame synchronization remains unverified. The baseline and prototype are
`campaignTutorial-sync-g1wafk74` and `campaignTutorial-sync-uwfdl5iu`.

An additional isolated preload flips the scene at `SDL_GL_SwapWindow` and
restores the retained backbuffer after swapping. In the headless, gamma-disabled
path, captured pre-swap pixels equal screenshot readback byte-for-byte for the
focused boundary scene, all three culling modes in the twelve-shape grid, and
the static-depth control. With test-only black static clear, the static-depth
baseline and flipped image also match each other exactly. In the focused
boundary scene both pre-swap and screenshot differ from retail by 756 pixels,
versus 2,288 before the prototype. This does not test an actual displayed
window, the PS3 gamma presentation path, arbitrary mixed render targets, or
all color/depth/stencil transfer semantics. The isolated source and runners
are `shape-flip-prototype/present.c`, `test_presentation.py`, and
`test_presentation_cases.py` in the ignored workspace.
A non-headless follow-up uses a 1920×1080 Xvfb window, no user desktop,
MSAA off and line/polygon smoothing disabled. The PS3 gamma shader is active
at swap. In the boundary-shape control, baseline and flipped displayed frames
differ at 1,534 pixels; each X11 window image, pre-swap capture and screenshot
are byte-identical within its own variant. The flipped displayed frame differs
from the retained retail capture in 756 raw pixels, versus 2,288 for the
headless baseline. Capture timing remains unverified. In a static/depth
control, baseline and flipped displayed frames are byte-identical; screenshot
and display differ in 1,700,352 pixels in both variants, including gamma.
These are narrowly scoped tests and do not establish mixed-pass or retail
parity. Earlier virtual-window runs had line smoothing enabled and must not be
used for no-filter pixel claims. Runners are
`shape-flip-prototype/test_gamma_1080_virtual.py` and
`shape-flip-prototype/test_gamma_static_1080_virtual.py`.
The same 1920×1080 virtual-window path was then used for the twelve-shape
grid with smoothing and MSAA off. Against the retained complete warmed retail
frame, baseline display has 7,454 raw differing pixels and the flipped
prototype has 5,616. Within either local variant, screenshot, pre-swap image
and X11 window image are byte-identical. The two local displays differ at
1,840 pixels. Retail frame synchronization and broader framebuffer behavior
remain unverified; runner: `test_gamma_grid_1080_virtual.py`.
Further 1920×1080 virtual-window A/B controls use asymmetric static and
dynamic geometry, near/far depth occlusion, static-to-main stencil transfer,
and unit/aspect/custom views in the same frame. Baseline and flipped-prototype
displayed frames are byte-identical in each control, and their sampled colors
confirm the intended visible geometry, depth ordering and stencil region.
Gamma is active; MSAA and smoothing are off. These are local-only controls,
not retail parity evidence, and do not cover every render target or state.
Their test scenes and runners are in the ignored `tests/drawlist/shape_flip_*`
and `networking/agent-work/shape-flip-prototype/` directories.
A retained-backbuffer control draws a red quad only after the virtual window
resizes, then leaves it untouched until capture. Both local variants retain
exactly 186,624 red pixels in the same bounds, and their screenshot, pre-swap
and X11 display images are byte-identical. An earlier version drew before
the test resize from 800×600 to 1920×1080 and left a 15,120-pixel remnant;
that run is invalid for orientation comparison. The corrected runner is
`shape-flip-prototype/test_gamma_retained_1080_virtual.py`.
The prototype's screenshot hook respects RGB and RGBA pack alignment, row
length and skips; a standalone check covers odd-width rows and padding. A
local 1920×1080 `Watermelon_Prepare_Screenshot` RGBA control produces
byte-identical baseline and flipped images, including distinct red-bottom and
blue-top samples. Pixel-pack buffers and other readback formats remain
unsupported by the hook, so it is not a production readback implementation.
The no-smoothing boundary display result remains unchanged after the RGB
diagnostic-hook correction.
An 800×600 letterbox test exposed a crop error: flipping only the viewport-sized
Watermelon RGBA readback left its source at framebuffer origin `(0,0)`, so
115,200 pixels differed from the local baseline. A separate test-only variant
mirrors the read origin within the SDL drawable before reversing rows. With
that variant, both the actual Watermelon RGBA and SAVEDATA RGB readbacks are
byte-identical to their respective local baselines and preserve asymmetric
color markers. This only covers CPU unsigned-byte RGB/RGBA reads from the
default framebuffer; offscreen framebuffer and pixel-pack-buffer reads remain
unsupported. The evidence and scripts are in `shape-flip-prototype/`.
The native screenshot paths call the backbuffer sampler even while a static
draw callback is active. In a paired callback probe, retail returned a 6,901
byte screenshot ticket; OpenEgg previously returned size zero because it
tried `GL_BACK` while the static FBO was the read target. OpenEgg now reads
the window backbuffer and restores the prior read framebuffer, read buffer and
pixel-pack state. The local ticket is also 6,901 bytes and the subsequent
static shape remains visible. An instrumented local control confirms that both
Watermelon RGBA and SAVEDATA RGB read framebuffer zero while static drawing
remains bound to its FBO. Matching ticket size is not proof of identical PNG
pixels. The retained retail log is `captures/static-screenshot-target/`;
the local scripts are `tests/drawlist/static_screenshot_target/` and
`shape-flip-prototype/test_static_screenshot_target_local.py`.
In a later paired capture, both callback PNGs decode to the same 1920×1080
image (2,073,600 matching pixels). Both images are a single colour, so this
checks only an empty backbuffer; it does not establish screenshot parity for
rendered scenes. Their encoded PNG hashes differ. The retail ticket filename
was zeroed by retrieval time, so the capture used the unique queued PNG with
the callback's reported size after the warmed-frame gate passed. Evidence is
in `captures/static-screenshot-png2/` and `shape-flip-prototype/static-screenshot-png/`.
With an asymmetric red quad already rendered before the static callback,
the 1920×1080 decoded screenshots differ at 582 of 2,073,600 pixels
(99.971933% exact). Retail has two 291-pixel edge rows at intermediate red
values; OpenEgg has solid red or black. Both runs requested MSAA off. The
cause of these edge values is not established, and this result does not prove
general screenshot parity. The retail capture passed its warmed-frame gate;
the callback ticket was selected by its reported size and unique zeroed
10-byte filename. Captures: `captures/static-screenshot-asymmetric2/` and
`shape-flip-prototype/static-screenshot-asymmetric/`.
The later target-aware test hook was also used with the actual SAVEDATA PNG
writer in an isolated executable and save directory. At 800×600 letterbox,
divisors 1, 2 and 4 produce baseline/prototype images with identical pixels
and dimensions 800×450, 400×225 and 200×112. This is a local A/B check, not
retail encoding or synchronization evidence.
A further isolated hook experiment reads color-attachment heights for 2D
texture and renderbuffer FBOs and handles mapped pixel-pack buffers after the
read. A synthetic 8×6 test compares 32 combinations per variant: RGB/RGBA,
CPU/PBO, texture/renderbuffer, and pack alignment 1/2/4/8. Cropped odd-width
reads, padding/skip canaries and distinct RGBA alpha values pass for baseline
and vertically inverted source storage. Mesa Intel HD 530 reports zero MSAA
samples. This is a GL-only test, not retail evidence. Other attachment types,
PBO mapping failures, error preservation and mixed-target lifetimes remain
unresolved, so this hook is not production-ready.
A test-only fallback now copies and updates pixel-pack buffers if mapping
returns null. An injected null map exercised that branch and all 32 synthetic
cases still passed, including RGB/RGBA alpha, crop and padding checks. The
injection does not create a real driver GL error or memory failure, so it does
not establish error preservation or production safety.
An 800×600 virtual-window letterbox control was rerun with MSAA and smoothing
disabled. Baseline and flipped-prototype displayed frames are byte-identical;
each matches its screenshot and pre-swap image, with black top and bottom
bars. This is one local A/B scene, not a retail comparison.

## Tutorial loading screen

A test-only overlay holds the original loading draw branch at five progress
values, using the same fixed PS3 tip on each engine. Retail uses 1920×1080,
MSAA disabled, and three screenshot tickets per state; its second and third
tickets match at every state. OpenEgg uses the same resolution and MSAA
setting. The scores include every pixel; frame synchronization beyond the
held state and warmed retail pair is **UNVERIFIED**. The bar region is the
bottom 1920×20 pixels.

| Controlled progress | Full frame exact | Bar region exact | Retail mask samples | OpenEgg mask samples |
| --- | ---: | ---: | --- | --- |
| 0% | 99.426022% | 100.000000% | PASS | PASS |
| 25% | 99.421103% | 99.687500% | PASS | PASS |
| 50% | 99.398341% | 99.166667% | PASS | PASS |
| 75% | 99.394483% | 98.958333% | PASS | PASS |
| 100% | 99.394483% | 98.958333% | PASS | PASS |

At 75% and 100%, the script's mask geometry is offscreen; the sample check
therefore does not verify masked drawing. Before the aspect-projection depth
fix, OpenEgg clipped the grey mask at z=+0.03; it is now visible at 0%, 25%
and 50%. A separate zero-Z diagnostic helped isolate the clipping issue but
altered the script and was not a parity result. The PS3 script
uses configure progress for the mask; after setup completes, the separate
waiting-for-X branch intentionally shows the full bar. Probe scripts and raw
captures are under `networking/agent-work/graphics-parity/loading-test/` and
`captures/campaignTutorial-stable-mpr8iiiq` / `campaignTutorial-sync-l6w28c9n`.
The prototype also passed all five loading-mask sample checks. Its bar-region
raw differences against the same retail capture were 0, 120, 320, 400 and 400
pixels at 0%, 25%, 50%, 75% and 100% respectively, unchanged from the saved
post-depth-fix results. The prototype capture is
`campaignTutorial-sync-gf8gjhqh`; these samples and stable tickets do not prove
frame synchronization or complete loading-screen parity.
