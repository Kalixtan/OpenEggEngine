# Particle lifetime

The PS3 `PARTICLE` lifetime methods have been implemented:

- Setting the maximum writes both maximum and remaining lifetime.
- Setting the remaining lifetime does not change the maximum.
- Life percentage is remaining divided by maximum, clamped to 0..1; a zero
  maximum returns 0.

A synthetic instance matched 17/17 PS3 readings, including zero, negative
and oversized lifetimes. The test uses an isolated copy of the PS3 ELF: its
factory returns a zeroed scratch object and manager enqueue is disabled.
The normal retail factory returns null. OpenEgg's equivalent synthetic
instance is available only for headless tests with
`GE3_TEST_PARTICLE_INSTANCE`; its ordinary factory still returns null.

The retail scripts examined use script-owned particle tables. The native
particle update, manager lifecycle and a real constructed particle remain
untested. A paired ordinary manager probe matched 16/16 readings.
