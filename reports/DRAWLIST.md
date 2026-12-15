# DrawList checks

These results cover only the listed cases. They do not establish full retail parity.
Retail behavior below is traced from the PS3 executable; most edge cases have not yet been captured on retail at runtime.

PS3 `setAttrDepthTest` (`0x7e514`) reads the raw first argument payload and
records comparison index 2 for nonzero or 7 for zero. `setAttrDepthWrite`
(`0x7e5b0`) records whether that payload is nonzero, and `setAttrCulling`
(`0x7e64c`) records it unchanged. OpenEgg follows these traced paths for a
supplied argument. Behavior without an argument is not established: the native
wrappers read the first payload without an argument-count check. Read-only trace:
`networking/agent-work/ghidra-depth-wrappers.log`.

The retail sort comparator (`0x46a34`) compares unsigned order keys strictly.
For up to 32 entries, sort helper `0x30d488` uses insertion that moves an
entry only before strictly greater keys, preserving equal-key input order.
OpenEgg uses a stable sort, consistent with that traced path. Larger groups
use additional merge helpers; their tie ordering and retail runtime behavior
have not been verified. The read-only traces are retained in the ignored
`networking/agent-work/ghidra-draw-sort-comparator.log`,
`ghidra-draw-sort-calls.log` and `ghidra-draw-merge.log`.

A 40-list equal-key control exercises the merge path: all 40 processes report
their draw callbacks, the last list's red marker is `(249, 0, 0)` on both
engines, and the warmed retail frame matches 99.968750% of raw pixels (648
differ). This checks the final visible list only, not the order of every
intermediate list; full sort stability and rendered-frame synchronization
remain unverified. Probe and input provenance are saved under the ignored
`networking/agent-work/graphics-parity/captures/equalkey-40-files/`.

The `rotateZ` vector-offset wrapper rounds integer offsets to binary32 before
adding them to the vector angle (PS3 instructions `0x7fff8`–`0x8000c` and
`0x80034`). OpenEgg now follows this order; a local `16777217` offset case
distinguishes it from adding the integer at double precision. Retail runtime
and the underlying `atan2` implementation remain unverified for this case.

The PS3 interpreter (`0x44d4c`) records the active stencil descriptor at
renderer `+0x88` for attribute push/pop. `setAttrDefaultStencil` invokes the
GPU reset (`0x30a02c`) without changing that descriptor. OpenEgg preserves it
too, so a subsequent attribute pop can restore the earlier stencil settings.
A paired test writes stencil on the left, resets the hardware state, pushes,
changes and pops attributes, then draws across both halves. Retail and OpenEgg
both restrict red to the left. The second and third retail captures match and
the red/black sample gates pass. Full-frame output differs at 648 edge pixels
(99.968750% exact); that score excludes no pixels. Frame synchronization and
other stencil sequences remain unverified. Reproducer and captures are under
`networking/agent-work/graphics-parity/` and its `captures/stencil-default-stack-retail/`
directory.

The font and distance attribute setters now round integer arguments to float
before the native helper, and use the PS3 `fsel` branch for unordered inputs.
The trace is at `0x815f8`–`0x81650` and `0x3e080`–`0x3e0ac`. Local checks cover
NaN, signed zero and integer rounding beyond 2²⁴; retail runtime behavior for
these edge cases and resulting pixels remain unverified.

## Function checklist

Each row reports a **scenario**, not overall function parity. Every one of the
57 retail bindings is listed, including those without a valid pixel capture.
Cases may exercise multiple functions, and a function can appear more than once.
Full-frame scores include background; rows marked half-frame or quarter-frame use
a 960×1080 or 480×1080 region of a matched 1920×1080 capture; quadrant rows use
960×540 regions. Interior scores exclude edge pixels and
can hide real errors. See [GRAPHICS.md](GRAPHICS.md) for methodology and
individual scene details. UNVERIFIED means no comparable pixel capture is listed;
it does not necessarily mean the function is absent or untested in other ways.
INVALID marks a capture whose setup does not support a parity comparison.
Script-error rows report runtime behavior rather than pixel scores.
In the older pixel rows, PASS means the listed interior/diagnostic check passed;
it does not mean an exact full-frame match or verified function parity. The
excluded pixels and raw scores remain part of the evidence and can contain real
rendering differences. Some older capture gates requested all
screenshots during the same update; that does not prove stability across frames.
Their results require independent-frame checks before claiming parity.

For the donut capture, all 2,320 differing pixels are intermediate retail
edge colours versus solid OpenEgg colours. This includes 216 pixels on the
red rectangle control, so the difference is not limited to donut geometry.
The retail screenshot routine reads a separate framebuffer and contains an
averaging path; the captured evidence does not establish whether screenshot
readback or rasterization causes these differences. Both captures used MSAA
disabled. No pixels are removed from the full-frame score.

For the textured helper line, retail `drawShapeWithTexture` selects a texture
render configuration for the existing shape. Its draw submission binds
vertex attributes using that configuration and the shape's original stride.
The helper's line vertices contain positions only; how the texture attributes
are read from that buffer needs further tracing. The explicit-UV line is a
separate control and does not establish the helper's texture behaviour.
The PS3 line writer stores two 12-byte position records; the draw submission
uses shader attribute sizes to advance through the same buffer. A diagnostic
using the second position as the first UV and zero for the final UV reproduced
the sampled texture transition and reduced raw differences from 3,633 to
3,367. The final UV reads beyond the written records, so zero is an unverified
assumption and the diagnostic is not a production fix. Those results used
the previous one-pixel OpenEgg line width. Two independent
retail boots produced identical captures for this scene.
Reusing a line after plotting a third position produced the same retail image
as the fresh-line case. That control does not confirm the diagnostic UV
explanation; shader attribute bindings and buffer contents still need tracing.
Separate buffer probes matched retail vertex counts and overflow reports for
the one-, four-, and six-argument `plotVertex` forms.

| Function / scene | Result | Renderer | Full frame | Nonblack pixels | Interior nonblack | Excluded foreground | Unexplained differences |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| `VIDEOHELPER_DrawLine` — unequal endpoint depth and occlusion | FAIL | software | 99.937114% | — | — | — | 1304 raw pixels |
| `VIDEOHELPER_DrawLine` — textured unequal-depth line | FAIL | software | 99.876157% | — | — | — | 2568 raw pixels |
| `VMSHAPE.plotVertex` — textured line with explicit UV and unequal depth | FAIL | software | 99.868248% | — | — | — | 2732 raw pixels |
| `VMSHAPE.plotVertex` — four-argument textured line | FAIL | software | 99.799479% | — | — | — | 4158 raw pixels |
| `VIDEOHELPER_DrawPolygon` — triangle outline | FAIL | software | 99.875000% | — | — | — | 2592 raw pixels |
| `VIDEOHELPER_DrawThickRect` — fresh and cached shapes | FAIL | software | 99.706115% | — | — | — | 6094 raw pixels |
| `VIDEOHELPER_DrawThickLine2D` — diagonal line | FAIL | software | 99.929784% | — | — | — | 1456 raw pixels |
| `VIDEOHELPER_DrawFilledDonut` — fresh eight-segment shape | FAIL (edges) | software | 99.888117% | — | 100.000000% | 10884 | 2320 raw edge pixels |
| `Entity.forceDraw` — two shapes through a nested draw list | FAIL (edges) | software | 99.875000% | 99.875000% | 100.000000% | 9016 | 2592 raw edge pixels |
| `drawShape` — tutorial loading mask at 0% | UNVERIFIED | software | 99.426022% | — | — | — | 11,902 raw pixels |
| `drawShape` — tutorial loading mask at 25% | UNVERIFIED | software | 99.421103% | — | — | — | 12,004 raw pixels |
| `drawShape` — tutorial loading mask at 50% | UNVERIFIED | software | 99.398341% | — | — | — | 12,476 raw pixels |
| `drawShape` — tutorial loading mask at 75% | UNVERIFIED | software | 99.394483% | — | — | — | 12,556 raw pixels |
| `drawShape` — tutorial loading mask at 100% | UNVERIFIED | software | 99.394483% | — | — | — | 12,556 raw pixels |
| `reset` — recorded commands discarded | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `reset` — discard control | PASS | Intel | 99.937500% | 99.653380% | 100.000000% | 2592 | 0 |
| `releaseReference` — called list survives release | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `nop` — inserted nop | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setDebugID` — zero, one and two arguments | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `drawShape` — direct | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `drawShapeWithTexture` — textured shape | INVALID | Intel | 99.806809% | 84.513086% | 99.751910% | 5713 | 3905 |
| `drawShapeWithTexture` — textured shape cleared | FAIL | Intel | 99.564863% | 64.896514% | 100.000000% | 10698 | 2141 |
| `drawShapeWithTexture` — textured shape fixed UV | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `drawShapeWithTexture` — textured shape fixed edge UV | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `drawShapeWithTexture` — textured UV gradient | FAIL | Intel | 99.968750% | 99.653380% | 100.000000% | 166536 | 149 |
| `drawShapeWithTexture` — textured UV gradient swapped | FAIL | Intel | 99.968750% | 99.653380% | 100.000000% | 166536 | 149 |
| `drawShapeWithTexture` — textured UV gradient shifted | FAIL | Intel | 99.968750% | 99.653380% | 100.000000% | 166536 | 149 |
| `drawShapeWithTexture` — textured UV gradient reversed | FAIL | Intel | 99.968750% | 99.653380% | 100.000000% | 166536 | 149 |
| `drawShapeWithTexture` — gradient fixed half step | PASS | llvmpipe | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `drawShapeWithTexture` — gradient fixed below half | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `drawShapeWithTexture` — gradient fixed above half | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setTexture` — configured shape, quarter-frame region | FAIL | Intel | 96.764275% | 86.552830% | 100.000000% | 21780 | 3861 |
| `setTexture` — sibling, fallback and area color samples | PASS | software | 99.875000% | — | — | — | 2592 edge pixels |
| `setTexture` — plain shape, quarter-frame region | PASS | Intel | 99.875000% | 99.480519% | 100.000000% | 1296 | 0 |
| `setTextureByHandle` — configured shape, quarter-frame region | FAIL | Intel | 96.764275% | 86.552830% | 100.000000% | 21780 | 3861 |
| `setTextureByHandle` — plain shape, quarter-frame region | PASS | Intel | 99.875000% | 99.480519% | 100.000000% | 1296 | 0 |
| `clearTexture` — configured shape, quarter-frame region | PASS | Intel | 100.000000% | N/A (empty) | N/A (empty) | 0 | 0 |
| `clearTexture` — plain shape, quarter-frame region | PASS | Intel | 99.875000% | 99.480519% | 100.000000% | 1296 | 0 |
| `drawTexture` — unmodified indexed texture, full frame | FAIL | Intel | 99.903067% | 99.462417% | 100.000000% | 4734 | 60 |
| `drawTexture` — path texture, half-frame region | FAIL | Intel | 97.852045% | 88.087597% | 100.000000% | 30172 | 4250 |
| `drawTexture` — missing path, texture binding control | UNVERIFIED | software | 99.968750% | — | — | — | 648 raw edge pixels |
| `drawTexture` — corrupt file, texture binding control | UNVERIFIED | software | 99.968750% | — | — | — | 648 raw edge pixels |
| `drawTextureByHandle` — unmodified indexed texture, full frame | FAIL | Intel | 99.903067% | 99.462417% | 100.000000% | 4734 | 60 |
| `drawTextureByHandle` — note distance texture, full frame | FAIL | Intel | 99.251206% | 96.679136% | 100.000000% | 18897 | 4066 |
| `drawTextureByHandle` — grayscale distance texture, full frame | FAIL | Intel | 98.958333% | 97.103129% | 100.000000% | 25056 | 4320 |
| `drawTextureByHandle` — handle texture, half-frame region | FAIL | Intel | 97.852045% | 88.087597% | 100.000000% | 30172 | 4250 |
| `setTextureSubImg` — palette entry zero made opaque, software, full frame | FAIL | software | 99.901524% | 99.453859% | 99.995666% | 4734 | 48 |
| `setTextureSubImg` — tinted palette grid, software, full frame | FAIL | software | 98.093750% | 89.428076% | 100.000000% | 117288 | 0 |
| `setTextureSubImg` — synthetic index grid, full frame | FAIL | Intel | 98.093750% | 89.428076% | 100.000000% | 117288 | 38232 |
| `setTextureSubImg` — shared palette mutated after assignment, full frame | FAIL | software | 98.093750% | 89.428076% | — | — | 0 under writeback model |
| `setTextureSubImg` — palette update, half-frame region | FAIL | Intel | 99.965567% | 92.537625% | 100.000000% | 843 | 21 |
| `setTextureSubImg` — synthetic alpha stripes, half-frame region | FAIL | Intel | 99.843750% | 99.133449% | 100.000000% | 4212 | 324 |
| `setTextureSubImg` — binding after palette update, quarter-frame region | FAIL | Intel | 99.931134% | 89.102564% | 100.000000% | 843 | 21 |
| `pushAttributes` — attributes | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `pushAttributes` — attribute colour | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `pushAttributes` — attribute raw | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `popAttributes` — attributes | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `popAttributes` — attribute colour | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `popAttributes` — attribute raw | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setAttrDefaultStencil` — descriptor restored after push/pop | UNVERIFIED | software | 99.968750% | 99.480519% | 100.000000% | 1296 | 648 raw edge pixels |
| `setAttrDepthTest` — depth test | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setAttrDepthTest` — depth test control | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setAttrDepthWrite` — depth write | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setAttrDepthWrite` — depth write control | PASS | Intel | 99.953125% | 99.480069% | 100.000000% | 2268 | 0 |
| `setAttrDepthWrite` — depth write shifted horizontally | PASS | Intel | 99.937500% | 99.306759% | 100.000000% | 3240 | 0 |
| `setAttrDepthWrite` — depth write shifted vertically | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setAttrDepthWrite` — depth no static | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setAttrDepthWrite` — depth persistence | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setAttrAlphaBlend` — no arguments, script error | PASS | runtime | — | — | — | — | — |
| `setAttrCulling` — culling invalid | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setAttrCulling` — culling modes | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setAttrCulling` — culling nested | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setupOrthoView` — direct | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setupAspectRatioOrthoView` — aspect projection | PASS | Intel | 99.947917% | 99.794450% | 100.000000% | 2160 | 0 |
| `setupAspectRatioOrthoView` — 128/129-byte warning boundary | PASS | runtime | — | — | — | — | — |
| `setupWorldView` — world | PASS | Intel | 99.980710% | 99.004975% | 100.000000% | 800 | 0 |
| `pushMatrix` — matrix stack | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `popMatrix` — matrix stack | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `translate` — transform | PASS | Intel | 99.984375% | 99.307958% | 100.000000% | 648 | 0 |
| `rotateZ` — rotate vector plus angle | PASS | Intel | 99.972270% | 99.601831% | 100.000000% | 1471 | 0 |
| `scale` — transform | PASS | Intel | 99.984375% | 99.307958% | 100.000000% | 648 | 0 |
| `setColour` — flat colour half step | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setColour` — flat colour rounding | PASS | llvmpipe | 99.875000% | 98.963731% | 100.000000% | 5184 | 0 |
| `setInterpolatedColour` — interpolated named colours | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setInterpolatedColour` — interpolated missing colour | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setInterpolatedColour` — interpolated colour objects | FAIL | Intel | 90.984375% | 0.000000% | 0.000000% | 1296 | 186948 |
| `setInterpolatedColour` — interpolated object terminated name | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setInterpolatedColour` — interpolated object nonempty terminated name | PASS | llvmpipe | 99.906250% | 99.480519% | 100.000000% | 3888 | 0 |
| `setColourHSL` — HSL numeric | FAIL | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 648 |
| `setColourHSL` — HSL named colour | FAIL | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 648 |
| `setColourWithLightnessShift` — colour lightness shift | FAIL | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 648 |
| `setColourWithLightnessShift` — colour lightness missing name | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setColourRef` — colour reference changed after recording | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `clear` — depth-only clear | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `clear` — depth clear permits farther draw | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `clear` — stencil clear | PASS | Intel | 100.000000% | 100.000000% | 100.000000% | 0 | 0 |
| `clear` — stencil preserved control | PASS | Intel | 99.968750% | 99.968750% | 100.000000% | 1944 | 0 |
| `drawStaticSurface` — static surface | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `drawStaticSurface` — static surface alpha | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `drawStaticSurface` — repeated depth/stencil, both sides | PASS | Intel | 99.937500% | 99.653380% | 100.000000% | 2592 | 0 |
| `setColourMask` — attributes | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setStencil` — no arguments, script error | PASS | runtime | — | — | — | — | — |
| `setDefaultStencil` — no arguments, script error | PASS | runtime | — | — | — | — | — |
| `setAttrStencil` — stencil clear | PASS | Intel | 100.000000% | 100.000000% | 100.000000% | 0 | 0 |
| `setAttrStencil` — stencil preserved control | PASS | Intel | 99.968750% | 99.968750% | 100.000000% | 1944 | 0 |
| `setAttrStencil` — wrapped stencil references, full frame | PASS | software | 99.953125% | 99.826389% | 100.000000% | 2916 | 0 |
| `setAttrStencil` — zero comparison value | INVALID | software | — | — | — | — | — |
| `setAttrDefaultStencil` — stencil clear | PASS | Intel | 100.000000% | 100.000000% | 100.000000% | 0 | 0 |
| `callDrawList` — called list survives release | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `callDrawList` — entity list with selection flag, full frame | FAIL | Intel | 99.258488% | 96.712205% | 99.892303% | 17333 | 15198 |
| `multMatrix` — matrix changed after recording | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setVertexShaderParam` | UNVERIFIED | — | — | — | — | — | — |
| `setFragmentShaderParam` | UNVERIFIED | — | — | — | — | — | — |
| `hack_setFragmentShaderParam` | UNVERIFIED | — | — | — | — | — | — |
| `printArray` — explicit break and wrapped lines | FAIL | software | 99.225936% | 80.031599% | 100.000000% | 22689 | 0 |
| `printArray` — text shadow, varied sizes and alignment | FAIL | software | 99.603492% | 83.188157% | 100.000000% | 11215 | 20 |
| `print` — text shadow size +0.2, full frame | FAIL | software | 99.550106% | 85.022076% | 100.000000% | 12892 | 0 |
| `print` — text shadow size -0.2, full frame | FAIL | software | 99.759500% | 65.727441% | 100.000000% | 6957 | 0 |
| `print` — tall icon alignment, full frame | FAIL | software | 99.603636% | 54.561035% | 100.000000% | 11250 | 612 |
| `print` — wide icon alignment, full frame | FAIL | software | 99.647377% | 90.024421% | 100.000000% | 10338 | 612 |
| `print` — icon alignment, full frame | FAIL | Intel | 99.417679% | 65.815474% | 100.000000% | 16173 | 3021 |
| `print` — center aligned, quadrant | FAIL | Intel | 99.553241% | 72.666116% | 100.000000% | 3121 | 580 |
| `print` — right aligned, quadrant | FAIL | Intel | 99.566744% | 73.501652% | 100.000000% | 3041 | 604 |
| `print` — center multiline, quadrant | FAIL | Intel | 99.702353% | 74.563139% | 100.000000% | 2094 | 380 |
| `print` — default font, quadrant | FAIL | Intel | 99.555748% | 72.857985% | 100.000000% | 3103 | 542 |
| `printUntranslated` — font attributes, quadrant | FAIL | Intel | 99.537616% | 76.898612% | 100.000000% | 3196 | 669 |
| `printTranslated` — distance attributes, quadrant | FAIL | Intel | 99.700424% | 84.034132% | 100.000000% | 2311 | 317 |
| `splitString` | UNVERIFIED | — | — | — | — | — | — |
| `splitStringMidWord` | UNVERIFIED | — | — | — | — | — | — |
| `printArray` — default font, quadrant | FAIL | Intel | 99.556134% | 72.855963% | 100.000000% | 3096 | 568 |
| `setFontRenderAttributes` — printUntranslated, quadrant | FAIL | Intel | 99.537616% | 76.898612% | 100.000000% | 3196 | 669 |
| `setDistanceTextureRenderAttributes` — printTranslated, quadrant | FAIL | Intel | 99.700424% | 84.034132% | 100.000000% | 2311 | 317 |
| `resetFontRenderAttributes` — print, quadrant | FAIL | Intel | 99.555748% | 72.857985% | 100.000000% | 3103 | 542 |
| `resetFontRenderAttributes` — printArray, quadrant | FAIL | Intel | 99.556134% | 72.855963% | 100.000000% | 3096 | 568 |
| `drawAnimation` | UNVERIFIED | — | — | — | — | — | — |
| `drawModTexture` — texture command | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setOrderTransparent` — transparent list ordering | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setOrderTransparent` — transparent order reversed creation | PASS | Intel | 99.968750% | 99.653380% | 100.000000% | 1296 | 0 |
| `setOrderAlphaTest` | UNVERIFIED | — | — | — | — | — | — |
| `setOrderLast` | UNVERIFIED | — | — | — | — | — | — |

The following script-output checks do not produce pixel scores:

| Function | Local checks | Retail comparison |
| --- | ---: | --- |
| `splitString` | 6/6 | 15/15 captured cases match |
| `splitStringMidWord` | — | 5/5 captured cases match |
| `print` | 8/8 | 14/14 measurement cases match within 0.00001; visual case fails |
| `printArray` | 1/1 | Measurement not compared; visual case fails |

These counts cover only the cases listed; local checks alone do not prove retail parity.
The PS3 `print` and `printArray` wrappers both call text layout helper
`0x40650`, which initializes empty bounds and returns the input scale for a
single line. OpenEgg's array path now uses the same vertical bounds and return
value as `print`, and initializes empty bounds. Local checks cover single-line,
multiline and empty arrays. A paired PS3/OpenEgg probe with Courier font
matches all five captured result records: empty, bounded empty, single-line,
multiline and a multiline `print` control. Retail initializes an empty bounded
result with left at the right endpoint and right at the left endpoint; OpenEgg
now does the same. This covers the recorded result values, not text pixels or
all argument forms. Probe and logs are under the ignored
`tests/drawlist/printarray_bounds/` and `networking/agent-work/` directories.

The PS3 `drawTexture` wrapper (`0x7c6d0`) converts the Z argument in both
12- and 14-argument forms from a float payload or, for every other tag, its
raw signed payload. OpenEgg previously substituted zero for nonnumeric tags in
these two forms. It now uses the same conversion as the other numeric
arguments. A local probe supplies a string-tagged Z to each overload and checks
that both record its nonzero raw payload; the DrawList suite passes 53/53.
Non-numeric Z values have not been compared on retail at runtime.
The [function inventory](DRAWLIST_INVENTORY.md) records native addresses and remaining gaps.
Screenshot downsampling remains unverified and is listed in GRAPHICS.md; it is not a DrawList function.


The wider headless DrawList suite passed 50/50 local cases. The retail overlap
cases are recorded in [GRAPHICS.md](GRAPHICS.md). Retail sorts the entity range
of the draw queue; process pre-draw and post-draw lists remain in submission
order. Both creation orders now match the retail foreground interior. The first
reverse-order capture was taken too early and did not represent the settled frame.
Batched
state and drawing probes are in [DRAWLIST_BULK.md](DRAWLIST_BULK.md).

The retail animation palette setter updates the animation's active palette;
DrawList opcode 8 reads that palette during replay. OpenEgg now does the same.
The palette-change probe renders locally but the retail capture is black,
including an opaque control shape. Retail reports a valid, advancing animation
and resolves the test colour. Its setup is not yet validated, so it cannot
establish runtime parity.

The matched textured-shape case still fails. Its source image is white with
varying alpha; the largest residuals occur at partial coverage. Retail and
OpenEgg use linear filtering and the same blend factors in the traced path.
The reason for the residual is not yet established.
Retail also requests display gamma 1.1; applying that curve only partly reduces
the residual, and its effect on screenshot readback is unverified.
The traced texture-address command sets the texture gamma field to zero in
this path. The screenshot helper reads RGB from a back-buffer pointer.
For 32-bit images the native upload selects linear A8R8G8B8 (`0xa5`), and
the sampler command uses linear minification and magnification (`2`).
The native shape configuration selects the `TextureTrans` program for the
default texture type; OpenEgg selects its corresponding texture shader.
The retail `TextureTrans_f` microcode matches RPCS3's cached fragment bytes.
Its operations sample the texture, compare alpha to zero, discard, and
multiply by the input colour, matching OpenEgg's shader at that level.
The sample and multiply write full-register destinations; the alpha
comparison has a separate precision field, which still needs runtime checking.
Both fixed-UV controls produce opaque white, so they do not validate
partial-alpha sampling. A synthetic alpha-ramp probe is queued.
The first ramp probe accumulated translucent draws without clearing. A cleared
local control shows that its local and retail images correspond to roughly
15 and 26 draws respectively. That comparison cannot establish shader parity.
With a clear before each draw, the ramp matches 99.984375% of the full frame;
324 differences fit the writeback model. Most ramp pixels are excluded from the
interior metric. The original textured shape, also cleared each draw, matches
99.564863% of the full frame with 2,141 unexplained differences. Its interior
matches, but 10,698 foreground pixels are excluded, so it still needs work.
All 2,141 unexplained differences are one value below the current model at
half-integer interpolation ties; this does not establish a rounding rule.
A separate half-tie-down fit, `(3 * local + left + 1) / 4` with integer
division, leaves 10 differing pixels, all within one channel unit, in the
retained cleared capture. This is a diagnostic fit only: the 9,023 raw
differences and FAIL status remain, and the source of the apparent horizontal
mixture is not established. The retail capture is a single frame without a
stability gate. The calculation is reproducible with
`networking/agent-work/drawlist-parity/shape-clear-half-tie.py`.

The interpolated-colour object case also fails. The retail wrapper passes the
second object's raw payload to a C-string lookup without checking its type.
The tested payload has no terminator in its RGB words, so the lookup can read
past those words; the terminated-object control matches in its interior.

A synthetic `setTexture` probe gives the same four sampled colors on both
engines: PS3 sibling, sibling with area 0, fallback, and a `drawTexture`
control. The matched 1920×1080 frames differ at 2,592 vertical edge pixels;
the full-frame score is 99.875%. The case passes its color controls, not an
exact pixel comparison. Missing and corrupt textures are present in the fixture,
but this capture does not independently verify their handling.

For path-based `drawTexture`, PS3 `0x3f398` → `0x3f24c` loads through
`TextureCache_getOrLoad`; its failure path returns Video's fallback texture.
OpenEgg previously skipped the draw entirely on load failure, leaving an older
texture bound. A control binds a red texture, draws a missing path, then draws
the configured shape again: retail leaves the second shape invisible; OpenEgg
used to draw it red. OpenEgg now binds the fallback and clears it after drawing.
Separate warmed retail controls for a missing path and corrupt PNG each match
the local samples and differ by 648 raw edge pixels (99.968750% full frame).
The pre-fix missing-path comparison differed by 187,272 pixels. The controls
use a generated one-pixel red texture and include an additional retail bootstrap;
they do not establish rendered-frame synchronization or all area/path cases.
The local missing, corrupt and successful-texture checks pass. Probe and traces
are retained under `networking/agent-work/graphics-parity/` and
`networking/agent-work/ghidra-texture-geometry.log`.

The no-argument `setAttrAlphaBlend`, `setStencil` and `setDefaultStencil` probes
reached their pre-call markers on both engines and stopped with a script error
before their post-call markers. The native wrappers at `0x7e644`, `0x804c8`
and `0x80710` each return `-1` immediately. These are runtime error checks,
not rendered-image comparisons or evidence for other calls and arguments.
The local DrawList suite passed 50/50 cases.

In a separate stencil probe, `setAttrStencil(VIDEOPARAMS_DISABLE, ...)`
produced an invalid comparison value in the PS3 command stream. RPCS3's RSX
thread failed verification before a screenshot could be captured. Native
`0x30a02c` selects lookup value `0x1e00`, and `0x1dece4` writes it directly
to the GPU command. OpenEgg currently treats that input as `ALWAYS`. Physical
PS3 behavior is unknown; this is not evidence of a retail hardware crash.

For valid stencil comparisons, native `0x30a02c` masks the reference to eight
bits. OpenEgg now does the same instead of letting OpenGL clamp it. A matched
software-rendered probe tests references `256` and `-1`: both regions were
invisible locally before the fix and match retail afterwards. The raw foreground
score is 99.826389%; 972 edge differences fit the writeback model.

The direct-animation palette replay probe remains inconclusive: the retail
positive control rendered black, so it cannot validate the palette change.
The trace at `0xa0de0` and `0x44d4c` supports reading the active palette at
replay, but the visual result still needs a working retail fixture.

`splitString` and `splitStringMidWord` both call retail helper `0x40e90`.
The parser at `0x402c4` appends a space glyph; the wrapping loop advances
the source cursor for it, even at the string terminator. OpenEgg now follows
that behavior. A headless matched-font probe agrees on all 20 captured cases,
including empty strings, UTF-8, CRLF, caret breaks, integer arguments and
selected markup. The native parser treats `{L1}` and `{(R)}` as ordinary
characters here; OpenEgg now does the same. Coverage remains limited.
A first local run without the font produced extra differences and is not a
valid comparison.
The first expanded probe timed out during retail startup; an Intel-renderer
retry reached the script marker and provided the markup comparisons above.
The local text suite passes 10/10 checks.

Integer-first text tables use PS3 helpers `0x10b88`, `0x141cc` and
`0x13fcc` to select inclusive numeric alternatives and substitute the number.
This form is used by the game's time-description scripts. OpenEgg previously
rendered these tables empty. `print` and nested `printArray` entries now handle
string format values, ranges, fallback alternatives and escaped percent signs.
Twelve paired retail/OpenEgg layout controls agree within 0.00001, including
negative and open ranges and two nested-array cases. The helper's other table
types, malformed patterns, and full pixel output remain unverified. Probe and
logs are under `networking/agent-work/graphics-parity/captures/drawlist-plural_format/`.

Sixteen further paired controls cover integer format values, nested untranslated
and formatted tables, empty selectors, first-match ordering, whitespace and
non-numeric percent tokens. They agree within 0.00001. The nested formatter
(`0x14678`) parses decimal argument indices, including multiple digits, treats
zero as the first argument, and reduces `%%` to one percent. Five additional
cases for those tokens now match the retail bounds. Retail leaves a closing
bracket visible when whitespace precedes `]` after an upper range bound;
OpenEgg now follows that traced cursor behavior. Logs are under
`networking/agent-work/graphics-parity/captures/drawlist-plural_format_extended/`.

Seven further paired controls cover unused sparse arguments, a present argument
before a sparse hole, percent escaping with a hole, bounded malformed selectors
and 18 nested choices. These and the preceding sixteen controls match within
0.00001. OpenEgg now skips unused unresolved argument slots and follows the
traced selector cursor for the tested malformed patterns; its recursion limit
is 128. Float format values, referenced missing slots, unterminated selectors,
buffer-limit behavior and recursion beyond that limit remain unverified.
Out-of-range argument indices remain safe on desktop; the native pointer
access is not verified. Logs are under
`networking/agent-work/graphics-parity/captures/drawlist-plural_format_sparse/`.

Retail string resolution uses a 0x1000-byte scratch buffer (`0x106cc` and
`0xc9788`). Four paired ASCII controls at and beyond the 4095-byte limit now
match exactly, including untranslated and nested substitution tables; OpenEgg
previously measured three extra glyphs for overlong direct formats. A fifth
control with a complete two-byte character at the limit matches its own plain
text control on both engines, but their measured widths differ by 0.074219, so
it is not a cross-engine match. Desktop truncation keeps whole UTF-8 sequences.
The native copy loop does not advance when a multi-byte sequence cannot fit;
that potentially unsafe case was not run. First-float scratch contents and
referenced missing-argument pointer behavior remain unverified. Probe and logs:
`networking/agent-work/graphics-parity/captures/drawlist-plural_format_limit/`.

Paired font probes found missing runtime glyphs. Retail font lookup `0x44074` and `0x4387c` generates and caches missing glyphs through `0x41e40`; native face setup `0x101f80` initializes a 64-pixel face, then divides glyph metrics by the font JSON pixel size (256 for Courier, 64 for Russian). OpenEgg builds fallback atlases from the user's retail TTFs for Courier Latin-1 and Russian ASCII, and caches additional codepoints as individual padded textures, including glyph 0 for missing characters. Six Courier tests (`€`, `M€`, `中`, `M中`, `€€`, and `☃`) match retail print widths; six captured Courier bitmaps including `€` match byte-for-byte. Courier and Russian fallback measurements now match all 11 sampled retail strings per font within 0.00001, including Courier `é` and Russian `A?B`. A direct PS3 memory read identified FreeType 2.4.4 in the face's library object. OpenEgg now builds the upstream 2.4.4 source and uses auto-hinting for these generated fallback glyphs. Fifteen captured retail glyph textures (ASCII letters, digits, punctuation and a missing glyph) match the bundled rasterizer byte-for-byte; the prior system FreeType auto-hinter matched 98.82%, 66.52% and 87.65% of their nonzero-union pixels, respectively. The Russian TTF matched the user's PSARC by SHA-256. Retail passed glyph-load flags 0, so this does not establish that its build used the same explicit flag. Other fonts and dynamic cache eviction remain unverified. A matched 1920×1080, MSAA-off Russian glyph screenshot captures the same visible missing-glyph box. Tracing `0x41e40` showed the native glyph bitmap is surrounded by a transparent one-pixel border, and `0x3f4b8` maps the full padded texture onto the glyph. Adding this border to fallback atlas UVs improved exact full-frame match from 94.3618% to 94.8229% and foreground-union match from 33.9028% to 36.6470%. Auto-hinting improved those raw scores to 94.8864% and 38.0366%; upstream FreeType 2.4.4 further changed them to 95.6899% and 47.1964% in the latest production capture. A two-pixel atlas gap preserves the individual one-pixel borders and leaves these scores unchanged. A confirmed local alpha-only shader experiment worsened foreground match to 36.0765%; it was not retained. FreeType TrueType interpreter 35 also worsened foreground match to 34.9790%; interpreter 38 produced the unchanged 36.6470% baseline. Neither experiment changes the implementation. Before auto-hinting, first-row glyph crops had raw foreground exact matches of 44.159% for M, 31.329% for the missing-glyph box, and 36.742% for ?. The difference affects generated glyphs generally, not only missing-glyph selection. These raw scores retain real edge and shape differences; raster/shader parity remains unresolved. Native `0x41e40` marks generated glyph textures type 9; `0x55bb4` selects shader slot `+0x814c`, which video setup identifies as TextureGrey. Atlas type 8 selects TextureDist. A retail shader log shows TextureGrey samples alpha, applies a threshold, and uses the draw color. OpenEgg now uses that grayscale path for generated fallback glyphs. A live PS3 read found no configurable threshold parameter and zero bytes for the shader constant `fc32` at bytecode offset 0x20, matching the zero discard threshold. The TextureGrey path improved raw full-frame agreement to 95.6469% and raw foreground-union agreement to 46.9085% with the former system FreeType. With the bundled 2.4.4 build the latest raw scores are 95.6899% and 47.1964%. A paired colored, half-alpha glyph scene matches the sampled solid RGB value `[153, 178, 204]` exactly; raw full-frame agreement is 96.0477% and foreground-union agreement is 52.1999%. The existing writeback model predicts 100% of its foreground within one channel level; this is diagnostic only. In isolated colored glyph crops, that model leaves 0 of 5,756 M pixels, 439 of 4,249 missing-glyph pixels and 799 of 2,222 question-mark pixels outside one channel level. Captures are in `networking/agent-work/graphics-parity/captures/font-dynamic-color/`. Glyph textures are under `networking/agent-work/graphics-parity/captures/font-russian-chars/`. A separate Courier scene remains UNVERIFIED because retail captures have not been stable across frames; no aggregate score is assigned. One forward-order retail capture omitted the final glyph, while a later capture of the same scene, a reverse-order capture and an initialization-logging control rendered it. In the later forward-order capture, native memory inspection found all seven lists had 16/512 commands, zero work bytes used and six valid four-vertex glyph shapes. The old stability gate requested all three screenshots during one update, so byte-identical images did not establish cross-frame stability. A new control requests frames 30, 60 and 90: the retail final `€` is present, absent, then present (295 pixels differ), while OpenEgg's three captures are identical. The retail gate rejects the sample as unstable; this does not establish a capacity failure. The cross-frame probe and failed retail gate are saved under `networking/agent-work/graphics-parity/captures/font-frame-sync/`. A further five-sample retail gate at frames 30, 45, 60, 75 and 90 also failed: the final glyph was visible in the first and last samples only, and adjacent post-warmup frames differed by 731, 92 and 295 pixels. The corresponding five OpenEgg samples are pixel-identical; both sets of images and gate results are in `networking/agent-work/graphics-parity/captures/font-sample-gate/`. Three consecutive identical samples at frames 88–90 had passed, showing that this alone does not prove long-term stability. In one capture, the `€` region of the other rows matched the writeback model on all 1,690 foreground pixels; this is diagnostic and does not validate the unstable scene. The original raw retail samples `networking/agent-work/graphics-parity/captures/font-sample-gate/retail-sample-{0..4}.png`, its `gate.json`, and `retail.png` were accidentally overwritten by a subsequent marker control; the quoted five-sample figures are retained results, not independently reproducible from those original images. The new marker captures are in `captures/font-frame-marker/`: four of five contained the final red marker while one did not. This detects some incomplete frames but is not a validated completion guarantee. In sample 0 the marker is present, yet compared with the corresponding local sample 6,505 raw pixels differ; 70 differences remain outside the unproven 3:1 horizontal diagnostic (tolerance 1), within x=274–288, overlapping the ñ glyph. The marker therefore cannot by itself certify the glyph output. Pixel parity remains unresolved. As a diagnostic only, the existing 3:1 horizontal writeback model predicts 100% of the latest foreground pixels within one channel level; the raw mean foreground error is 5.312; this does not change the raw score or establish the cause of remaining differences. Retail caches individual glyph textures; OpenEgg packs fallback glyphs in an atlas. Unsupported Courier `中` still matches the observed fallback width; unsupported Chinese differs for Helvetica. Masking either TTF in an isolated mount did not crash the engine, but Courier cannot load without its TTF and Russian missing ASCII falls back to zero width. Logs: `networking/agent-work/graphics-parity/captures/drawlist-utf8_font_matrix/` and `networking/agent-work/graphics-parity/captures/font-dynamic-pixels/`; traces: `networking/agent-work/ghidra-font-dynamic.log` and `networking/agent-work/ghidra-font-lookup.log`.

Numeric `printArray` values expose a retail scratch-buffer quirk. PS3 helper
`0x10e28` writes text for strings, tables and integers but leaves the output
buffer untouched for a float. In a paired probe, `["A", 1.25]` and `[12, 3.5]`
therefore measured identically to `["A", "A"]` and `[12, 12]`. OpenEgg now
preserves the preceding converted item for a float within the same call;
three mixed/predecessor cases and three integer cases match the captured
retail bounds. When a float is the first entry, the retail scratch buffer's
initial contents depend on allocation history; three such cases remain
mismatched and OpenEgg retains its existing float formatting rather than
guessing those bytes. The Ghidra trace and paired logs are in the ignored
`networking/agent-work/ghidra-print-value.log` and
`networking/agent-work/graphics-parity/captures/drawlist-printarray_numeric/`.

`setupAspectRatioOrthoView` calls native helper `0x3e4a0`, which records
a projection and identity matrix. One matched-renderer 1920x1080 red-quad
probe matches on all 523,260 interior foreground pixels; 2,160 foreground
pixels are excluded by the edge mask. The 1,080 pixel differences all fit the
3:1 writeback model. Other aspect ratios, depths and transforms remain untested. A paired
script probe produced one work-buffer overflow warning with 128 bytes and none
with 129 bytes on each engine. Retail uses an additional bootstrap call;
the tested operations are the same. It checks warnings, not overflow replay.
For this aspect-view work buffer, overflow helper `0x52ed8` sets a warning
flag at DrawList offset `0x25`. Native reset `0x3d6d4` resets the cursor and
releases retained references through `0x3ca7c`, but does not clear that flag.
OpenEgg also retains its warning flag across reset. This trace does not verify
whether subsequent overflowing commands are replayed correctly; the focused
read-only trace is in `networking/agent-work/ghidra-work-reset.log`.
A paired script control confirms the same observable warning behavior: the
first overflow logs once and an overflow after resetting the same list logs no
second warning on either engine. The retail script includes an additional game
bootstrap; both tested list operations are identical.

`drawModTexture` retains its texture and records opcode 10 in the native
wrapper at `0x7bea4`. In a matched-renderer probe with a non-null texture,
the retail screenshot is pixel-identical to a control without this call.
OpenEgg matches all 185,652 interior foreground pixels; 1,296 foreground
pixels are excluded and the 648 raw differences fit the writeback model.
This does not test texture lifetime or invalid inputs.

`nop` records opcode zero at `0x7be30`. A retail probe with `nop` between
colour and shape commands is pixel-identical to the retail control without
`nop`. OpenEgg matches all 185,652 interior foreground pixels; 1,296 are
excluded and all 648 raw differences fit the writeback model.

A `reset` probe records a translated green shape, resets the list, and then
records a red shape. Retail and OpenEgg match on 185,652 interior foreground
pixels. A control without the reset shows the green shape in both engines and
matches on 371,304 interior foreground pixels. The reset and control exclude
1,296 and 2,592 foreground edge pixels respectively; their raw differences
fit the writeback model. This checks command discard, not all reset state.

A headless matched-font `print` probe originally found mismatched widths and
vertical metrics. Native `0x40650` uses 1.13 line spacing, while `0x3f4b8`
uses glyph ink edges. OpenEgg now matches 14 captured measurement cases within
0.00001, including centered and multiline text. These checks do not verify
rendered glyph pixels or all wrapping cases. `Video.getTextWidth` now
matches 12 additional retail readings for ASCII, UTF-8 and missing control
bytes, including `é` (0); it previously returned 0.40234 for that case.

The `drawTexture` / `drawTextureByHandle` probe draws the same non-null texture
in separate halves of one matched 1920×1080 frame. Both regions have 88.087597%
raw foreground agreement and 4,250 unexplained pixels; 30,172 foreground pixels
per region are excluded from the interior score. Both engines reported a non-null texture object; that alone does not verify
the underlying resource. The matching residuals may share a sampling cause,
but they do not yet establish it.

A four-region texture-state probe compares path binding, handle binding,
clearing and a textured positive control. Configured shapes still have
86.552830% raw foreground agreement and 3,861 unexplained pixels per region.
A plain-shape control originally differed by 74,922 pixels for each binding: 
retail drew white while OpenEgg drew a texture. The configured-shape clear
case differed by 124,416 pixels: retail drew nothing while OpenEgg drew white.
Native `0x55bb4` selects the shape render configuration; the draw list retains
the shape for replay. OpenEgg now keeps plain shapes untextured and discards
normal texture-shader draws with no bound texture. Both cases now match in
the tested regions. The cleared configured-shape region is empty on both
engines, so the adjacent textured region serves as its positive control.

`setDebugID` with zero, one and two arguments leaves the retail capture
pixel-identical to its no-call control. OpenEgg matches the foreground interior
for this case; edge pixels remain excluded as shown in the table.

A text-rendering probe exercises four print variants and font-attribute changes
in separate 960×540 quadrants of a 1920×1080 frame. All four have visible text
on both engines and fail the pixel comparison. The default `print` quadrant
initially matched 18.094855% of nonblack pixels, with 10,189 differences
outside the writeback model. Native `0x3f4b8` offsets the first glyph by its
bearing. After matching that offset, it reached 67.613435%. Glyphs also inherited
disabled blending from a preceding clear; applying the texture-distance render
configuration raises this quadrant to 72.881556%, with 550 unexplained pixels.
The other cases still fail and do not isolate every remaining cause.

Static controller icons now use the same `PS3_` texture override lookup as
retail's texture loader. A matched CROSS-icon probe uses the 90×90 PS3 asset
on both engines; its full-frame raw foreground score is 65.515292%.
Native glyph construction divides icon width by height as integers before
multiplying by 0.98. OpenEgg now uses that result for drawing and spacing. A
synthetic 2:1 icon matches retail bounds to within one pixel, with 90.024421%
raw foreground agreement and 612 differences outside the writeback model.
A 1:2 icon also matches the observed zero-width layout to within one pixel;
its raw foreground score is 54.561035%, with 612 unexplained differences.
In those older captures all 612 are on the second line: its `A` is one pixel left of retail. Treating
the parser's trailing space as the last glyph on every final line worsened both
the alignment probe and text checks, so that experiment was reverted. The
native multiline width and rounding path required further tracing.

After the later PS3-traced centered-alignment arithmetic change, a fresh
OpenEgg wide-icon capture has 7,186 raw differing pixels against the retained
retail frame, compared with 7,312 in the older local capture. The optional
horizontal 3:1 diagnostic (one-channel tolerance) leaves zero differences,
versus 585 for the older capture; this model does not establish parity or
exclude pixels from the raw score. The retained retail image is a single frame
without a stability or synchronization gate. The tall-icon retail PNG is
missing, so its fresh local capture cannot be compared. Reproducer and images
are in `networking/agent-work/graphics-parity/recapture_icon_local.py` and
`captures/print-icon-wide-fresh/` and `captures/print-icon-tall-fresh/`.

Native line helper `0x3f570` and `0x3f608`–`0x3f60c` computes the
center of the bounds and subtracts half the text width with single-precision
fused operations. OpenEgg now follows that operation order for `print` and
`printArray`. The text suite passes 17/17 locally. The existing icon images
have not been recaptured after this change; it is not yet known whether this
changes their pixel scores.

`setTextureSubImg` records opcode 15, which updates a texture's palette
reference without changing the currently bound texture. OpenEgg previously
changed the binding; it now preserves it. A two-texture control shows identical
before/after binding regions in retail and OpenEgg after the fix (OpenEgg had
18,215 differing pixels between those regions before). The direct retail-to-
OpenEgg pixel comparisons still fail, including indexed-texture sampling. A
retail control without the palette command changes both rendered regions,
confirming the palette update is observable.

The retail `Palette4bTrans` fragment descriptor points to a 768-byte program.
RPCS3's cached program matches it except for four bytes in a runtime constant
block. Its decoded shader samples the index texture, then the palette, and
discards the configured transparent value. A synthetic indexed texture with four known alpha values
showed that retail blends palette alpha while OpenEgg previously rendered it
opaque. Enabling blending raises that probe from 24.783362% to 99.133449% raw
foreground agreement. The previous game-texture score used different assets:
retail selected a 120×120 `PS3_` override, while the local fixture supplied
only the 60×60 original. With the same asset on both engines, the palette-update
region reaches 92.537625% raw foreground agreement, with 21 unexplained pixels.
Those 21 differences are half-value rounding ties in the observed writeback
model; this observation does not establish that every edge is correct.

Without a palette update, the PS3 image's original green entry is opaque.
OpenEgg's colour-key heuristic incorrectly made it transparent. Excluding
indexed textures from that heuristic raises the matched-asset control from
2.368038% to 99.462417% raw foreground agreement. The control still has 60
differences outside the writeback model.

A separate probe changes palette entry zero to opaque red on a game texture.
Retail renders that entry red; OpenEgg previously forced it transparent when
the source image had a colour-key-like corner. The matching-asset capture
now reaches 99.453859% raw foreground agreement, with 48 unexplained pixels.
The earlier 1.751289% result also used different assets and is not a valid
before-and-after comparison.
Both captures used software rendering at 1920×1080 with MSAA off.

A synthetic 60×60 indexed checkerboard reproduces the remaining sampling
mismatch: 89.428076% raw foreground agreement, with 38,232 unexplained pixels.
The interior score excludes 117,288 foreground pixels and is not a reliable
standalone score for this high-frequency pattern. Replacing nearest filtering
with linear filtering made the result worse (0.086655% raw foreground), so
that experiment was reverted. A shader log from this palette scene shows a
texture lookup followed by a separate palette lookup; OpenEgg currently
expands the palette before sampling. The effect of this ordering still needs
isolation before changing the renderer.

A shared-palette probe assigns one palette to two independent indexed textures,
then changes its entries after the recorded commands have been reset. Both
engines show the new colours on both textures. The post-change retail image was
captured after warmup and matched two successive captures pixel-for-pixel; the
pre-change retail image was captured only once and is preliminary. Both runs
used 1920×1080 and MSAA off. The post-change comparison differs at 39,528 of
2,073,600 pixels; a horizontal writeback diagnostic accounts for those pixels,
but does not establish their cause or prove pixel parity. This covers only the
tested shared-palette mutation. Native opcode 15 calls `FUN_0030a7e0` with the
texture's palette field and the retained palette, without changing the binding.

For the indexed checkerboard, all 38,232 differences unexplained by the
current writeback model are half-value ties that match rounding down. The
alpha-stripe case has 648 such ties. Other saved captures contain both
half-up and half-down outcomes, so a single rounding rule is not established;
these observations do not change either score. The matched game-image palette
case still has 21 differences outside the writeback model in each half-frame.

A retail shader log from the text scene shows TextureDist derives its edge
width from the screen-space derivative of atlas coordinates. Its shader
metadata identifies the two style parameters used as width multiplier and
threshold. OpenEgg now follows that formula for glyphs. In the combined
`printTranslated` / distance-attribute case, raw foreground agreement rises
from 65.914371% to 81.619234%; the other three cases change slightly downward
and all still fail. Text rasterization needs further checks.

A four-quad grayscale distance-texture probe improved from 42.500000% to
97.103129% raw foreground agreement after applying the traced TextureDist
formula to textured quads. It still has 4,320 unexplained differences; the
100% interior score excludes 25,056 foreground pixels and is not proof of
parity. Both captures used 1920×1080 with MSAA disabled.

A retail note texture drawn with four distance-attribute settings reached
96.679136% raw foreground agreement after removing an OpenEgg-only note
threshold adjustment (previously 57.003073%). The case still fails with
4,066 unexplained differences. Its 100% interior score excludes 18,897
foreground pixels; it does not establish parity. Captures use 1920×1080,
MSAA off, and the same asset and script.

The distance gradient's remaining differences form vertical bands across the
transition and an outer edge; their cause is not yet established. A proposed
selection-shader probe produced the same output with and without selection, so
it did not demonstrate that the selected shader ran and is not scored.

The retail selection setter writes the entity's dynamic list flag; resetting
that list leaves the flag intact. OpenEgg now retains the dynamic list and
preserves its selection flag across reset. A nested-list probe improved from
0% to 96.712205% raw foreground agreement after keeping the calling list's
render state during replay. The remaining 15,198 unexplained pixels are a
failure. Retail captures with the selection flag on and off are pixel-identical,
including when the native entity handle is passed. The scene therefore does not
prove that retail selection was active or explain the original colour mismatch;
selection-shader and nested selection-state parity remain unverified. A later
flag control exposed timing sensitivity in the earlier nested scene. A new
confirmed-off control has exactly matching nested and direct halves within
each engine; retail versus OpenEgg still differs on 11,856 texture pixels.
The traced RPCS3 writeback model reproduces that frame exactly, but is only a
diagnostic; raw scores remain unchanged and the original selection case
remains unverified. A separate automatic-entity control confirms selection
alpha 0 hides the texture in both engines, while selection off shows it; raw
captures differ at 5,928 and 11,856 pixels respectively, both exactly
explained by the diagnostic writeback model. An alpha-0.5 sentinel probe initially differed because pulse states were
different. Explicit pulse-on and pulse-off controls match under the diagnostic
writeback model. Retail initializes pulse enabled; OpenEgg now does too. The
selected-list queue now defers selected submissions to the native entity-end
boundary and replays each in two passes using the traced depth tuple and
selection uniforms. This is provisional: incomplete retail captures prevent
full pixel verification, and state restoration needs more focused tests. A red-background
alpha-0.5 probe shows retail RGB (95,32,32) versus OpenEgg (159,32,32);
a black first-pass diagnostic predicts the retail frame exactly after the
writeback model. An overlap probe also shows retail drawing selection over a later green
entity while OpenEgg leaves that region green. Queue boundaries and depth
state still need implementation.
A uniform-colour shape path now uses the selection shader. The earlier seven-Z
sweep is unverified: changing draw order moved the missing shape, and adding a
trailing command produced a partial frame despite the same-tick capture gate
passing. In a five-frame retail capture, the first three frames displayed all
seven shapes and the last two omitted one; the stability gate correctly
rejected it. The apparent Z=0.5 depth mismatch and associated score cannot be
trusted. A completion-validated retail capture is needed; selected-depth and
the two-pass queue still needs validated retail tests. A selected-list followed
by a postDraw shape preserves the sampled gray and red interiors in both
engines, with 6,588 raw frame differences. Four post-warmup retail captures
were identical; this does not guarantee frame completion or verify all depth
and culling combinations. A selected list ending with front-face culling exposed a frame-state mismatch.
Native queue rotation at 0x44a30 resets culling and depth descriptors; clear
reapplies them via 0x30a414. OpenEgg now follows this behavior. In the
selected culling control, retail and OpenEgg both show the green sentinel and
cull the later red shape; raw differences fell from 5,238 to 108 pixels. Five
retail samples were identical, but frame completion is not proven. A separate
no-clear control moves the sentinel twice after leaving front culling enabled.
Retail captures all three positions; OpenEgg previously retained only the
first because its GL culling state did not follow the reset descriptor. The
frame boundary now synchronizes GL culling, and all three interiors match;
raw differences fell from 10,584 to 324 pixels. Five retail captures agree,
but frame completion remains unproven. Native descriptor reset is traced;
the precise native hardware reapply point is not yet known.
Other selection parameters remain unverified. OpenEgg's
selected distance shader now receives texture dimensions instead of UV extents,
but this path still needs a validated retail visual control.

Draw-list submissions are now collected across frame phases before replay,
with only the entity range sorted. A retail mutation probe confirms that a
preDraw reference observes the entity's later list reset: both engines show
black at the original red shape and blue at the replacement shape. The full
frames still differ at 6,048 pixels, including a postDraw marker discrepancy;
this is a scoped lifetime check, not a pixel-parity pass. The 55 local
DrawList checks and headless tutorial boot smoke pass. Selected-list two-pass
and inherited-depth behavior remain open.

Retail depth-state opcodes reapply both the compare mode and the write mask.
OpenEgg now tracks the comparison index and reapplies both fields on either
setter. Matched depth-write-toggle and push/pop controls retain 972 and 648
raw edge differences respectively, with no unexplained differences under the
writeback diagnostic. Their comparison scripts exit nonzero because the raw
images are not exact. Selected-list inherited-depth behavior is still open.

The PS3 command interpreter at `0x44d4c` copies the caller's selection flag
into the child list before executing opcode 2. The overwritten flag persists
on the child. OpenEgg now keeps that flag with the referenced command buffer
and reads it at replay time. A local repeated-call regression confirms the
first call overwrites the child's flag and the second sees the updated value;
all 51 local DrawList checks pass. The selection image above remains a failure:
this state fix does not explain its remaining pixel differences.

The local capture tool now rejects an empty capture by default, so two black
frames cannot be mistaken for a passing visual test. Intentional empty cases
must opt in and have a separate positive control.

The tutorial exposed a static-surface regression: OpenEgg cleared the surface
to black instead of the retail colour scheme's `clear` colour, and the ground
stopped drawing after its first frame. The retail refresh trace sets `clear`
with alpha 1 before clearing. A repeated depth/stencil probe on both sides of
the screen now matches the saved retail interior, with 1,296 edge differences
consistent with the writeback model. An isolated tutorial boot smoke test now
checks that its background and ground remain visible. The single-sample depth
transfer is an approximation; multisample surface sharing remains unverified.

A headless retail tutorial display capture revealed a scene-wide colour
shift. Retail startup sets video-output gamma to 1.1, and applying that
power to several OpenEgg flat colours exactly predicts the sampled retail
colours. OpenEgg now applies gamma 1.1 to PS3 presentation when MSAA is off;
the unmodified render target remains available for screenshot requests. A
virtual-display check verifies one colour and raw-frame retention. An OpenEgg
tutorial display capture now matches the sampled retail background and ground
colours. The two tutorial captures are not frame-synchronised, so no scene-wide
pixel score is claimed.

A four-region alignment probe compares left, right, centre and multiline text.
The retail line helper aligns by measured ink width, including its trailing
space, while OpenEgg used summed advances. The corrected placement brings the
single-line centre and right bounds within one pixel of retail. The combined
foreground match rose from 26.651521% to 67.111795%; glyph rasterisation still
fails, including 10,467 unexplained differences across the four regions.

Icon tokens now use their own glyph metrics when calculating aligned text
width, including the first icon's bearing. A retail icon alignment scene has
matching outer bounds, but still has 3,501 unexplained pixels. Its foreground
score is 65.515292%; the 100% interior score excludes 16,228 pixels.

`setTexture` PS3 sibling, fallback and area: local synthetic test passes, including missing and malformed files binding the shared failure texture; retail pixels have not been captured. The PS3 loader trace selects the sibling only when its resize flag is set and it exists.

The nonempty terminated-name capture matches the colour interior in both engines; it does not validate reads beyond the known COLOUR payload. The unterminated colour-object case remains a recorded failure, not a deterministic parity contract.

The `Video.setTextShadowSize` probes use the same text scene with values +0.2
and -0.2 on both engines. Native glyph quads expand or contract with the value.
The previous +0.2 OpenEgg capture differed at 76,877 pixels; after the change it
differs at 9,329. The negative case differs at 4,987 pixels. The 3:1 writeback
model explains all of these differences, but is diagnostic only; both
rows remain failures on raw pixels. A zero-shadow tutorial before/after capture
is byte-identical.

A paired text scene with varied sizes and alignments exposed a right-aligned
`printArray` offset. Native `0x82580` builds the array text and calls the same
line helper as `print`; the single-line OpenEgg path now uses that helper's
measured-width rule. The scene improved from 20,981 to 8,222 raw pixel
differences; 20 remain outside the writeback diagnostic. A separate explicit-break and wrapped array probe still fails: 70,222 raw
pixel differences remain after correcting the traced 1.13 line spacing.

The comparison-zero scene reached its retail script marker, then RPCS3 terminated
its RSX thread on an invalid stencil comparison enum before a screenshot. Native
lookup maps comparison index 0 to `0x1e00`; this observation does not establish
a PS3 hardware crash or a pixel result. The case is INVALID pending a usable
retail observation.

A companion scene replaces only the zero comparison with ALWAYS and preserves
all other stencil commands. Retail and OpenEgg both produce red/red/blue/blue
at the four panel centers; 4,320 of 2,073,600 raw pixels differ, all consistent
with the horizontal writeback diagnostic. Its successful capture establishes
that these surrounding operations run in RPCS3; it does not establish the
zero-comparison result on retail hardware.

RGB and RGBA texture upload controls use synthetic 4×4 images at 1920×1080,
MSAA off, with matching scene hashes and stable retail screenshot pairs. The
retail decoder and texture creation path (`0xce348`, `0x4ab18`, `0x581a0`)
retain source pixels; OpenEgg previously made matching primary-colour corners
transparent. After removing that upload keying, the solid-image capture has
2,592 raw differences in 2,073,600 pixels. The mixed-image capture has 59,310
raw differences, of which 2,592 exceed one channel value. These controls do not
establish complete texture parity.

The PS3 `counterWeights.png` generated-palette scene, compared against its
previous retail screenshot, has 746 raw differences and a 99.797006% interior
match. Its unmodified-palette control has 2,042 raw differences and a 99.995666%
interior match. Both use llvmpipe, 1920×1080, MSAA off, and the PS3 texture
variant; the older retail captures lack the newer stable-pair validation. The
interior metric excludes edge pixels, including real differences.

Ghidra confirms `releaseReference` (`0x7bd54`) releases and clears the native
list reference; `nop` (`0x7be30`) appends a zero opcode and payload. OpenEgg's
shared-buffer release and no-op command agree for these valid calls. This does
not verify invalid receivers or allocation failures.

The vertex shader parameter writer (`0x3d184`) compares its parameter index
as unsigned against 100 and skips command emission when it is larger. OpenEgg
now applies that limit; a local probe covers 0, 100, 101 and -1. This is based
on the native instructions, not a retail runtime capture. The native warning
for an invalid index has not been reproduced.

The lightness-shift helper uses PPC `fsel` at `0x3dff0` and `0x3dff8` to
clamp its result. OpenEgg now selects the correct branch for negative zero and
NaN, including in the shared HSL conversion. A local instruction-semantics
check covers signed zero, infinities and signed NaNs; the 51 local DrawList
checks pass. These edge cases have not been captured on retail, and this change
has not been shown to resolve the HSL pixel differences above.

The native replay interpreter (`0x44d4c`) dispatches vertex command `0x26`
to the shader's `+4` parameter object and fragment command `0x27` to its `+8`
and optional `+0xc` objects. OpenEgg now stores the two stages separately;
fragment writes no longer overwrite its approximate vertex transformations.
A local check covers equal parameter indices and entity/slot isolation. This
does not implement fragment shader parameters or establish visual parity.

A nested selection control records a selected child and calls it from a
nonselected parent. Both engines render the child; the second and third retail
screenshots match. The unmasked full-frame match is 99.200666% (16,575 pixels
differ). The retail log shows two draw callbacks where OpenEgg shows one, so
this is not a controlled pixel parity comparison. It does not establish
persistence of the child's flag. An earlier local run without the draw callback
is also invalid. A local diagnostic setting the test entity's internal
configured flag produces two callbacks per preDraw, but leaves the pixel
comparison unchanged at 16,575 differences. This isolates the callback gate
without establishing the retail configuration contract or the pixel cause.
A later retail retry with automatic entity drawing disabled reached the probe;
its second and third captures match. Against the saved local control, 16,575
pixels still differ. Callback timing differs between logs, so synchronization
and a controlled parity comparison remain unverified.

The PS3 `printArray` wrapper (`0x82580`) concatenates formatted items in a
0x800-byte buffer, preserving whole UTF-8 sequences and appending a space per
item. OpenEgg now applies that bound. A local boundary check covers ASCII,
multibyte truncation and a full buffer. At the native buffer limit the wrapper
can consume its last byte with a space and has no remaining byte for the final
terminator; OpenEgg keeps its string safely terminated instead of reproducing
an out-of-bounds read. Retail runtime behavior at this limit remains unverified.

The PS3 SwayingTree idle image is indexed; its source palette contains green,
red and blue mask entries. `COLOURSCHEME_SetGeneratedPaletteColour` at
`0x1d2fcc` calls `0x1d1ab4`, then `0x31b320`, which follows the texture's
`+0x4c` palette child and marks it dirty. OpenEgg now updates the indexed
image's palette instead of leaving the source mask colours visible. In a
controlled scene using the PS3 image and colour scheme 100, both engines
render fill RGB (195, 146, 0) and outline RGB (79, 53, 35), with the green
key transparent. The unmasked full-frame comparison is 99.783565% (4,488
pixels differ). Both captures were requested at frame 100, but rendered-frame
synchronization and complete in-level parity remain unverified.

Rechecking the numeric HSL scene with the current Linux build gives 648 raw
pixel differences, all on the two vertical edges; the solid interior matches.
All 648 fit a horizontal 3:1 sampling diagnostic when either rounding direction
is allowed for exact half ties. The existing diagnostic rounds those ties up
and therefore reports them as unexplained. This is only a diagnostic: the
sampling cause remains unproven and the full-frame result remains a failure.

The PS3 `printArray` wrapper (`0x82580`) visits occupied table nodes through
iterator `0xf1a88`; OpenEgg now uses GameMonkey's equivalent iterator instead
of stopping at the first missing numeric key. Local sparse-key and named-key
checks pass. Exact ordering across the two engines' table layouts and the
existing multiline pixel mismatch remain unverified on retail.

The five controlled tutorial loading-mask cases use the original loading draw
branch, with matching forced progress values and a fixed PS3 tip. The retail
second and third screenshots match at every value; rendered-frame synchronization
remains unverified. Point samples now detect the grey mask on both engines at 0%, 25% and
50%. At 75% and 100%, the mask lies offscreen, so passing
those sample checks does not establish mask rendering. The full-frame values
above exclude no pixels; focused bar scores, limitations and reproducible
commands are in [GRAPHICS.md](GRAPHICS.md) and the ignored loading-test README.

The loading screen's grey cover is a normal filled shape recorded in the
post-draw list, with depth testing and writing disabled. It uses aspect-ratio
ortho and positive ZINCER depth. Retail draws the cover at z=0.03; OpenEgg
previously clipped it. A controlled seven-depth test found retail visible at
z=-1 through +1 and clipped at -1.1. With a depth buffer seeded at z=0,
retail treats positive z as nearer; OpenEgg previously treated negative z as
nearer and clipped positive z. A cross-view test using a standard-ortho depth
at -0.5 brackets equality at aspect-view z=-0.5. OpenEgg now uses the
corresponding effective desktop depth mapping. All seven visibility samples,
seven depth-order samples and seven cross-view bracket samples match retail;
these samples do not establish every depth value or the precise RSX viewport
mechanism. Reproducible scripts and captures are in the ignored
`networking/agent-work/loading-natural/` directory.

The Linux build and all 52 local DrawList checks pass after the change. Four
retained retail depth pixel controls preserve their previous raw differences:
648 for depth test, 648 for depth write, 972 for its control and 648 for
depth persistence. None is an exact full-frame pixel match.

The PS3 `rotateZ` wrapper at `0x7ff30` accepts a scalar or vector, adds the
optional scalar to a vector angle, and omits the command for zero. OpenEgg
follows these traced valid-call paths. Malformed vector behavior and complete
pixel parity remain unverified.

The PS3 text splitting helper uses two single-precision additions for both
candidate line width (`0x41250` and `0x41258`) and committed word width
(`0x414c8` and `0x41554`). OpenEgg now rounds the intermediate sum in the
same order. A local boundary check covers values where combining the additions
in double precision changes the result; this is not a retail pixel capture.
The initial whole-string width also uses fused multiply-add (`0x41088`), now
reflected in OpenEgg. The boundary check covers fused versus separately rounded
calculation; 17 local text checks pass after the change.

Both PS3 split wrappers (`0x81e38` and `0x821e0`) copy their input through
`0xc9788` into a 0xa000-byte buffer. That helper copies at most 0x9fff raw
bytes and terminates the buffer. OpenEgg now applies the same byte limit;
local tests cover both wrappers and a UTF-8 sequence cut at the limit. Retail
runtime behavior for a truncated multibyte sequence has not been captured.

The `Entity.forceDraw` scene records two coloured shapes into a standalone draw list from two forced callbacks, then submits that list through a process draw list. The entity is enabled and marked visible; automatic entity drawing is disabled. At 1920×1080 with MSAA off, two independent retail frames are identical. A no-call control is solid blue on both engines, and the forced scene renders both shapes on both. The forced full frames differ at 2,592 pixels on shape edges; all other pixels match. The interior result excludes 9,016 pixels around edges and does not establish their cause or full parity. The test rejects unstable retail frames and checks the control before reporting. Harness, captures and logs are in ignored `networking/agent-work/graphics-parity/`; run `python3 networking/agent-work/graphics-parity/test_entity_force_draw.py`.

The polygon and thick-rectangle scenes use 1920×1080, MSAA off, and two identical consecutive retail frames. The polygon outline is substantially wider on retail in this setup; `Video.setLineWidth(1)` did not change the retail capture. The thick-rectangle fixture uses a 24-vertex cache: a previous six-vertex cache overflowed on retail and that capture was discarded. The causes of the remaining raster and edge differences are not established. Captures and scripts are in ignored `tests/drawlist/videohelper_*` and `networking/agent-work/graphics-parity/captures/`.

The unequal-depth line scene uses a depth-writing rectangle to hide part of a line. Two independent retail captures match; both engines show the same visible half of the line. The retained shape preserves both endpoint depths on its plain draw path; textured and shader-bound cache variants are unverified.

A polygon experiment changing desktop line width from 2 to 4 reduced raw
differences from 6,805 to 2,592 pixels. The retail trace below confirms the
four-pixel device setting.

A 720p follow-up could not compare matching dimensions: RPCS3 was configured
for 1280×720, but the game screenshot remained 1920×1080. The pair is not
scored; its captures and configuration are retained with the experiment.

The retail render setup writes `2 << 4` to the RSX line-width register.
The [RPCS3 register decoder](https://github.com/RPCS3/rpcs3/blob/master/rpcs3/Emu/RSX/rsx_decode.h)
interprets that value in eighths of a pixel, yielding a four-pixel line.
OpenEgg now uses that device width; the script-facing width remains separate.
Headless 1920×1080, MSAA-off comparisons now differ by 2,592 polygon pixels,
1,304 depth-line pixels and 2,568 textured-line pixels. Thick rectangles
remain unchanged at 6,094 pixels. Raw edge differences remain unverified.

A second thick-rectangle scene uses different, fractional coordinates. Two
independent retail captures match. Of 3,758 raw differences, all are consistent
with the observed horizontal screenshot writeback blend; the original scene
still has 2,210 differences unexplained by that model. This diagnostic does not
prove the edge pixels or the implementation are correct. The scene and capture
script are in the ignored `tests/drawlist/videohelper_thickrect_offset/` and
`networking/agent-work/graphics-parity/` directories.
In the original scene, the horizontal red edges lie on half-pixel boundaries:
retail covers rows 202–228 and 850–876, while OpenEgg covers 203–229 and
851–877. At the offset coordinates, these rows match. The cause of the
half-pixel difference is not yet established. Run
`python3 tests/drawlist/compare_thickrect_edge_cases.py` to reproduce the
diagnostic from saved captures; a two-pixel displacement control confirms it
does not accept that geometry error as a writeback difference.

A horizontal-line sweep around `y = 0.2` also shows different raster boundaries:
at `0.199999`, `0.1999999`, `0.2` and `0.2000001`, retail covers rows
850–876 and OpenEgg covers 851–877. Both cover 851–877 at `0.19999`.
This narrows the discrepancy to boundary handling but does not identify whether
the vertex transform or rasterizer causes it. An earlier capture omitted a
shape. After increasing the draw-list buffers, two independent reversed-order
captures and a forward-order capture contain all seven shapes and are identical;
the earlier omission's cause remains unconfirmed. Scene, capture script and
images are ignored under `tests/drawlist/videohelper_edge_sweep/` and
`networking/agent-work/`.

A headless blank-editor keyboard test reproduced a missing Basic Object: its
script failed while binding an entity shader, then again when setting a vertex
parameter. Both bindings now accept native entity handles. The object renders
and the menu reopens in the same test. A paired retail probe matches 5/5
completion readings for entity shader binding and vertex/fragment parameters;
it does not verify shader pixels. The user's separate partially blank menu
screen has not yet been reproduced.

Further headless keyboard checks selected a second Basic Object and a
second-row object, then reopened the Objects menu. Both menus remained
populated; the second Basic Object was visible during placement. These are
limited local checks and do not rule out the reported blank section with other
objects or save data. Harnesses and captures are in ignored
`networking/agent-work/editor-note-hang/`.

The native SauceBase draw previously ran immediately while the frame's
background clear was still queued. It now submits at the entity's draw-list
position. In a headless blank-editor fixture, one decoration each from Nature,
Lizzywanders and Hohokum now renders after placement. This is a visibility
check, not a retail pixel comparison or a test of every decoration.

The PS3 editor tutorial's `SlimeEyes` creature was placed in a headless retail
editor capture. Its sampled body and face resemble the reported screenshot;
OpenEgg also renders both parts. The captures differ in position and opacity,
and do not verify its animated or touched states.

The retail SauceBase draw at `0x1c25a0` calls the animation colour helper
`0x1d1b18`, which resolves both names through the active scheme table at
`0x1d0b48`. OpenEgg now uses that table and the same argument order as its
script-facing animation colour helper. A local editor fixture confirms an
active-scheme override reaches a Nature decoration; retail pixel matching,
transition timing and the native draw cache remain unverified.

A subsequent 1920×1080, MSAA-free retail editor capture shows a Nature
PineNeedles decoration after creation and configuration. The direct-launch
fixture bypassed the editor undo event after placement, so it checks rendering
only. OpenEgg also displays the decoration. A follow-up captures an unselected decoration after the retail post-draw
callback. Both engines report camera position (19.52, 10.98) and the same
scheme 152 `bg_out` and `bg_fill` values at ticks 180, 250 and 490. The
rendered decoration still differs at a later frame: common line colours
include RGB (184, 164, 154) on retail and (225, 200, 188) in OpenEgg. Cursor
animation and other editor elements differ, so this is not a pixel parity
score. A screenshot requested during update produced a partial frame and is
not valid evidence. Palette and draw state still need tracing.
The ignored fixture and captures are in `networking/agent-work/editor-note-hang/`.

A separate animation probe uses the same Nature FSA, palette names and scheme
on a black background. Both captures contain the same major palette colours,
including RGB (225, 200, 188) and (187, 166, 156); their edge coverage differs.
This narrows the editor mismatch but does not establish palette or blending
parity. A follow-up with the editor background failed its visibility gate and
was discarded, even though two consecutive captured frames matched.

The retail editor identifies the decoration's colours as `bg_out` and
`bg_fill`, bank 0. Reapplying those palette colours every update left the
sampled decoration region unchanged, so later palette replacement is not
established as the cause. A separate black-background animation probe showed
that changing DrawList RGB to 0.5 did not tint this animation on retail; its
three captured frames passed the visibility and stability checks. These
checks do not explain the editor mismatch.

A corrected standalone scene draws the same animation over an opaque editor-
coloured quad. Both engines produce the same major interior colours, while
edge coverage still differs; the retail capture passed its visibility and
stability gate. Reapplying the palette again in retail post-draw also left the
sampled editor region unchanged. The remaining difference is specific to the
editor scene or native entity draw path; its cause is still unknown.

The three consecutive black colour previews in the editor correspond to
schemes 87–89 in the supplied `Platformer/colours.dat`; their preview colours
are black in that data. A retail/OpenEgg script probe matches 21/21 sampled
readings for those schemes and their neighbours. Other black previews and
other retail data versions have not been checked.

Retail SauceBase draw `0x1c25a0` checks only `pulseAnimData[0].anim` when
choosing pulse or idle data. A retail editor probe with the first animation
stopped and a second animation playing kept the idle image. OpenEgg previously
selected pulse data if any entry played; it now checks the first entry. Local
checks also confirm the first playing entry selects pulse data. This fixes that
selection case, not the remaining decoration colour difference.

The native SauceBase draw also checks the static-draw flag and the first
pulse animation's hidden state. A retail editor probe with both set did not
draw the decoration. OpenEgg now skips that draw in the same case; local
controls still draw when either flag is clear. Missing or invalid first
animations in this state have not been tested.

Retail SauceBase reads each animation entry's `scaleX` and `scaleY` during
native draw construction. A Nature decoration probe using scale (2, 0.5)
showed the entry scales around the entity origin; with an offset of (1, 0.5),
the offset is scaled too. OpenEgg now applies the scale before the entry
translation. In two 1920×1080 headless checks, the visible bounds matched
retail within one pixel. Other scales, rotations and the remaining colour
mismatch are not covered by these checks.

Retail also applies the entity's `xFlip` value to the native decoration
transform. Headless probes with -1 and 2 showed a horizontal flip and a
doubled width respectively. OpenEgg now applies the value with the animation
scale; the sampled visible bounds match retail within two pixels. Rotation
and colour output need further comparison.

A further headless Nature probe combined a quarter-turn body direction,
`xFlip = -1`, and scale (2, 0.5). Retail and OpenEgg produced the same sampled
visible bounds at 1920×1080 with MSAA off. Pixel coverage and colour still
differ, and other rotation/scale combinations remain unverified.

Retail caches the native decoration draw list until the colour scheme or first
pulse animation's playing state changes, an explicit redraw is requested, or
the entity is being edited. In a retail Nature probe, changing an entry's
scale without a redraw left the image unchanged; requesting a redraw updated
it. OpenEgg now caches the corresponding draw data. Headless checks also
confirm that editing rebuilds it. Other cache invalidation cases and the
decoration colour mismatch still need comparison.

The retail native draw also reads `isTriColoured` and, when set, applies
`colour3` to animation palette entry 3. OpenEgg now does the same. A
headless CraigDangerComputer probe shows a visible change in both engines
when that flag is disabled; it does not establish pixel parity.

The retail SauceBase draw list uses its entity Z for the sort key and selects
the transparent tier when `alphaBlend` is present, including when its value is
zero. OpenEgg now uses the same order-key functions. Headless local checks at
Z = -3 produced `20000163` for a null flag and `30000e9c` for both zero and
one, as specified by the retail trace. An editor probe placed two overlapping
pine decorations in different palette banks, then changed the first entity's
flag from null to zero. The sampled retail decoration was unchanged, while
OpenEgg changed 302 pixels. Both placements and flag values were logged, but
the fixture bypasses editor undo and the cause of the mismatch is not yet
known. With each decoration isolated, retail's overlap matches its second
decoration in both cases; OpenEgg matches its second with a null flag and its
first with zero. Both engines report the same two scheme colours, but the
second decoration's sampled colour differs (retail RGB 201,139,80; OpenEgg
246,170,98). This does not verify the full ordering or blending path.
Retail produces the same darker sample with only one decoration and with
either palette bank 0 or 1. Its `structVis_fill` lookup remains unchanged
between ticks 180 and 490, so neither bank selection nor a changing script
colour explains that sample in these captures. Ghidra also shows that the
script colour getter and the native lookup both reach `0x1d0b48`; a separate
colour table does not explain it.
Reapplying the struct colour to the animation every tick was confirmed by a
retail log marker. The sampled solid decoration colour remained RGB 201,139,80;
the background changed, so this is not a full-frame comparison. This test
does not establish what changes the sampled colour.
