# Game and float bindings

`Float` is a string method in the tested PS3 build. Decimal, exponent,
trailing text, invalid and empty strings matched retail. Calls on float values
were not bound in the retail probe.

The player-fingers getter and setter share a flag initially enabled. Boolean,
negative-zero and vector argument probes match retail.

`GAME_GetNoteGotCircleGraphicShader` returns a new `SHADER` handle on each
call. Its type, identity and six tested vertex parameter indices match retail.
An unknown vertex parameter also returns zero and writes the same logger
message on both engines.

OpenEgg previously treated this shader as the sound-preview shader and drew
untransformed geometry. A retail shader trace and separate radius, thickness and
outline probes identified its polar vertex transform. OpenEgg now applies that
transform when this shader is bound.

Ghidra shows that each returned handle references the same native shader. A
retail scene that binds one handle and sets parameters with another also draws
the expected geometry in both engines.

A checked 1920×1080 comparison without MSAA matches 2,071,488 of 2,073,600
pixels (99.898148% raw). Retail has grey edge pixels where OpenEgg has hard
edges; the same difference appears on an unshaded control marker. Some geometry
pixels still differ, so this does not establish full shader rendering parity.
Earlier captures had script errors and should not be used as parity evidence.

The retail screenshot path reads the render surface when available and samples
it at twice the horizontal stride; the desktop path reads the framebuffer. In
this scene, the desktop screenshot API and direct framebuffer capture agree
exactly. On the unshaded marker, all 128 differing pixels fit a 3:1 horizontal
sampling model. Applying that model diagnostically leaves 1,159 differences in
the shader shapes; all foreground pixels on each side are within one pixel of
foreground on the other. This model is not used to mask or score test pixels,
and it does not establish whether the sampling difference comes from retail
rendering, screenshot readback or RPCS3.

The unbound-shape control completed after increasing the draw-list buffers.
It has 8,949 raw differences; all foreground pixels on either side have a
foreground neighbour within one pixel. A diagnostic 3:1 horizontal sampling
model leaves 5,617 differences. These are not caused by the note shader.

A depth-interaction probe with separate start and end markers matched 2,071,659
of 2,073,600 pixels (99.906395% raw) at the tested depths. The retail
depth-test and depth-write wrappers use the same settings as OpenEgg for this
case. Other depth values and custom vertex formats remain unverified.
