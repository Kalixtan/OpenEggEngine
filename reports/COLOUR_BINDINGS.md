# Colour bindings

`COLOUR_MakeInterpolatedColour(amount, first, second)` creates a new colour
using the retail HSL interpolation routine. The amount is clamped: zero selects
the second colour and one selects the first. Eight cases (24 RGB readings)
match the PS3 engine, including hue wrapping, mixed colours and grey. Invalid
arguments and unusual floating-point values have not been verified.

The colour manager transition methods and colour scheme helpers are implemented
from the PS3 traces. Captured probes match for linear and exponential timing and
colours, active colour snapshots, scheme selection and unknown colour names.
The palette helpers have retail return-value and visual comparisons for selected
inputs. Reloading during a transition and unusual inputs still need tests.

During a colour-manager transition, copying scheme colours reads the raw target
records rather than the manager's interpolated values. Four sampled frames
(eight colour readings) now match retail.
The initial scheme ID is 0. Scheme changes and repeat selections match the
tested retail cases with either value of the second argument.
The retail scheme transition progress starts at 1 and the traced scheme setter
also sets it to 1. The native update path only interpolates below 1; no normal
setter that starts that path has been identified.
The two-argument numeric `COLOURSCHEME_SetColour` overload applies its colour
and then raises a script exception in retail; OpenEgg follows that behavior.

## Visual comparison

A shared 1920 × 1080 scene was captured in RPCS3 and OpenEgg with MSAA off.
It sets two active colours and draws those colours and their midpoint. Interior
swatch pixels match after fixing the drawing helpers to use active colours.
Five-, six- and seven-argument interpolation, including explicit alpha, also
match their retail test swatches; each full frame matches 99.702353% of raw
pixels. The three-argument named-colour call with alpha also matches its retail
swatch at the same full-frame score.
The colour-name ID lookup matches all 47 retail names and an unknown-name case,
and no longer creates or changes colour-manager entries.
An earlier 69.931327% capture was invalid: the retail texture was absent even
though consecutive screenshots matched. With 300 frames of warm-up and a
check that the texture is present, the scene matches 2,067,428 of 2,073,600
pixels (99.702353% raw). No pixels were excluded. This tests two palette colour
entries, one palette alpha change, two named colours and their midpoint; it
does not establish parity for every colour-scheme function or input.
An additional palette scene using indices -1, 0, 15, 16 and 255, plus wrapped
alpha values, also matches 99.702353% of raw pixels.
A separate generated-palette scene matches 99.754437% of raw pixels for both
texture handles and paths. The path case required 600 frames of warm-up.
The animation-palette scene matches 99.902103% of raw pixels with both the
loaded scheme and custom active colours.

The scene and capture scripts are in the ignored test workspace. Other animation
palette configurations, scheme changes during transitions, other argument
forms, and palette edge cases still need dedicated retail comparisons.
