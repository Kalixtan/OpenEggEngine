# Input bindings

`setMousePos` moves the desktop cursor in normalized window coordinates.
`setLightBar` logs the requested controller and RGB values until controller
light-bar support is available. Both return null. The headless PS3 probe showed
no observable device effect; the active input vtable remains unverified.

The PS3 script wrappers were retraced in Ghidra: `setMousePos` converts two
arguments to floats and dispatches through input vtable offset `0x34`;
`setLightBar` forwards the controller index and three low bytes through offset
`0x84`. Both return null. The candidate zero-return and empty targets are not
enough to establish which vtable is active, so both remain unverified.

The tested PS3 build does not register `Input.translateString`. Its native
wrapper uses the localization lookup and falls back to the input string.
OpenEgg exposes it using the same lookup as `_`. Tests compared that lookup
with retail's `_`; they did not compare a retail `Input.translateString` call.
