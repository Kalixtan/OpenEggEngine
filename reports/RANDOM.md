# RANDOM

The seeded `RANDOM` object uses the PS3's MT19937 state and keeps its own
Gaussian cache. The global random functions share a separate generator.

27 headless retail readings match, including default, zero, negative and
positive seeds; values across the 624-sample state boundary; ranged values;
Gaussian cache reuse; and a mixed global sequence. `getNextInt` returns a
float on retail. Results were printed to six decimal places, so they do not
prove bit-exact floating-point results. Unusual argument types, overflow
boundaries and Gaussian math across platforms need further testing.
