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

In a combined-parameter diagnostic, the transformed geometry overlaps retail
but 2,480 pixels still differ, mainly around its edges. Both captures used
1920×1080 without MSAA; frame synchronization and shader colour handling still
need verification. A zero-parameter scene is black on both engines, but is not
meaningful evidence of rendering parity. The shader remains on the missing list.

Both engines still differ by 2,480 pixels when captured with
`SAVEDATA_reqSaveScreenShot(..., 1)`. Of 12,646 pixels occupied by either image,
10,166 match exactly. Retail has grey edge pixels where OpenEgg has hard edges;
the screenshot readback and rasterization paths both need further investigation.
In this scene, changing the shader colour parameter from 1 to 0 did not change
the retail image; changing the draw-list colour from white to red produced red
geometry on both engines. This does not verify every colour or parameter case.
