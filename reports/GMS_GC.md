# GameMonkey garbage collection

The memory and GC statistic getters are global GameMonkey functions backed by
the VM's memory usage, collection counters and collector state. A headless PS3
comparison matched 14 basic readings. A lifecycle probe also matched allocation
growth, full collection after crossing the hard limit, incremental collection,
and an active collector state. Actual byte counts and collection timing depend
on the runtime; these tests do not prove full collector parity. The warning
counter did not increase in either the lifecycle probe or a 400-frame stress
probe, and a 1,200-frame OpenEgg run, so its increment paths still need testing.

The PS3 `sysCollectGarbage` wrapper displays a diagnostic instead of invoking
the collector. OpenEgg displays the diagnostic in its window, or writes it to
stderr in headless mode. After dismissing the retail dialog in a virtual display,
retail and OpenEgg agreed on null returns and unchanged full-collection counts
for calls with no arguments, one argument, and extra arguments.

The PS3 collector at `0x000e24a8` has two warning increments. The first fires
when two incremental phases finish within 100 collection calls. The second is
in automatic full-collection limit adjustment: after collection, usage must be
below the soft limit but at least half the hard limit, while
`soft / hard - 0.1 <= 0.25`. The corresponding branches and constants match
the bundled GameMonkey collector. With ordinary positive limits, the second
condition cannot hold: usage would require soft to exceed half the hard limit.

The retained-allocation and burst probes did not trigger a warning. The branch
trace supports the implementation, but a positive runtime counter comparison
is still outstanding.
