# Input bindings

`setLightBar` and `setMousePos` are bound and return null. The headless PS3
probe showed no observable device effect. A PS3 input vtable candidate maps
the light-bar method to an empty function and the mouse setter to a zero-return
function; the active vtable and behavior with hardware still need verification.
OpenEgg currently leaves both devices unchanged.

The tested PS3 build does not register `Input.translateString`. Its native
wrapper uses the localization lookup and falls back to the input string.
OpenEgg exposes it using the same lookup as `_`. Tests compared that lookup
with retail's `_`; they did not compare a retail `Input.translateString` call.
