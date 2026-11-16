# AIHelper checks

Retail readings were captured headlessly in RPCS3 using the same test scripts and synthetic entities as OpenEgg.

| Function | Compared readings | Coverage |
| --- | ---: | --- |
| `face` | 18/18 | Immediate facing and a limited-acceleration turn over multiple ticks |
| `faceTarget` | 5/5 | Separate and coincident target positions |
| `leadTarget` | 15/15 | Stationary, moving and coincident targets; result type and facing |
| `facePos` | included above | REALPOINT returned by `leadTarget` |
| `findClosestEntity` | 21/21 | Raw ENTITY origin; unfiltered, numeric and string filters; radius, multiple bodies and an empty type |

These are focused cases, not full parity. Zero-speed and non-finite lead calculations, unusual rotation settings, multiple bodies and invalid arguments remain unverified. Retail crashed in one `facePos(vector2D(0, 10), entity)` probe; the valid probe uses a `REALPOINT`. OpenEgg raises a script exception for the incompatible vector instead of reproducing the crash. Retail also crashed in the tested two-argument string overload of `findClosestEntity`: the wrapper forwards the string object as the entity. OpenEgg reports that observed crash and raises a script exception when that overload has matching candidates. When there are no candidates, both engines return null in the tested case. Invalid and untested cases may differ.

Detailed traces, scripts and captures remain in ignored `networking/agent-work/` and `tests/`.

The existing physics comparison also matched 8,999/8,999 comparable readings after these changes; that suite does not establish full physics parity.

The nearest-entity radius calculation uses each body position and local dimensions, as in retail `0x2f4c8` and `0x2f5c8`. The multiple-body probe distinguishes this from simply combining offset fixture bounds. Other shape types and tie cases remain unverified.
