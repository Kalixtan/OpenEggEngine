# Entity registration

The PS3 creates `Platformer_GroundProcessNEW` as a native process and returns
a `PLATFORMER_GROUNDPROCESSNEW` handle distinct from its script table. The
constructor initializes fire thickness to `0.061` and the animation flag to
true. `registerGrounds` is a no-op; `setIsAnimating` uses the raw argument bits.

Headless retail comparisons match all 20 flag and handle readings, all 23
process identity and table readings, and all four retained-handle GC readings.
Indexed assignment fails in both engines; the error wording differs. The
headless tutorial boot smoke test also passes with ground visible.

The comparisons cover these scenarios, not every ground rendering or process
lifecycle case. The separate synthetic ground-scene probe still fails during
retail setup before it reaches the registration calls.
