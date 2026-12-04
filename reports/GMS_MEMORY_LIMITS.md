# GameMonkey memory limits

The three `sysSetDesiredMemoryUsage*` functions are global GameMonkey bindings.
Hard and soft set the VM's actual garbage collection thresholds; auto controls
whether the VM adjusts them after collection. The matching hard and soft getters
are supplied by the GameMonkey runtime.

The PS3 wrappers read the first argument's raw value word and ignore extra
arguments. OpenEgg follows that behavior for calls with at least one argument.
Calls without an argument raise an exception in OpenEgg; the retail trace reads
an unchecked stack slot and that case is not verified.

A headless retail comparison matched all nine readings: hard and soft readback,
null returns, auto toggles, a negative limit, float bit representation, and an
extra argument. The probe restores its limits before yielding. GC timing and
memory accounting can differ between platforms and were not verified here.
