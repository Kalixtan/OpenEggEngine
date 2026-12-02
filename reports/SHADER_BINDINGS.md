# Shader parameter lookup

Retail `SHADER.getFragmentShaderParamIndex` searches the bound fragment
program's parameter table. An unknown name logs an error and returns 0. The
note-circle and sound-preview shaders supported by OpenEgg share a retail
fragment program with an empty parameter table. Retail probes for multiple
names match OpenEgg's return values and logger changes.

The sound-preview shader's retail vertex table contains five parameters:
`aViewWorldProjection`, `aColour`, `aCurve`, `aRMin` and `aRMax`, in that
order. OpenEgg's indices and sound-preview parameter reads use this order.
The indices and unknown-name cases match retail probes. At 1920×1080 with MSAA
off, a ring scene matches 99.910494% of raw pixels. A second scene with four
curve and radius combinations matches 99.883488%. Each shape is present in
both captures and its white pixels are within one pixel of the other engine's.
Edge differences remain; these tests do not establish full rendering parity.

Other shader programs require their own verified parameter tables. Null shader
behavior and invalid argument cases remain unverified.
