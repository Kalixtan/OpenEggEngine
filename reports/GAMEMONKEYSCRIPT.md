# GameMonkeyScript and Logger

Retail exposes `format`, `globals` and `gmVersion` as global functions;
OpenEgg already provides them. Retail reports version 1.28. OpenEgg reports
the bundled GameMonkey version, 1.29.

`PS3ReloadAnims`, `check` and `closeConsole` belong to `GameSystem`; the PS3
implementations return without a result or side effect. `enableGC` now
controls the local VM's garbage collector.

The error filename, line and column getters and their clear method are bound.
Two file compilation errors matched retail's filename, line, zero column,
first-error retention and clear behavior. The retail probe skipped only the
error confirmation dialogs. An automatically loaded process compilation
error also matched. Dynamic-code and runtime-error probes left these fields
empty on both engines. A duplicate-parameter compiler error also left them
empty; parser errors carry source locations, while that compiler error does
not. Further error forms may need comparison.

`loadScript` caches successfully loaded files. The force argument and
`setAlwaysReloadScript` matched retail in ten readings, including setting
the flag before a file exists and converting float flags.

The plain and compressed JSON file writers queue data until
`SAVEDATA_SaveAll`. A nested table round trip matched retail in 13 readings.
Both produce compact JSON, but object key order differs and can vary between
OpenEgg runs. A game-data-area probe also matched the returned values and
showed that the queued files are saved into the save directory on retail.
A separate area-2 probe also saved matching data; loading it from area 2
returned null on both engines.
An extended file probe matched empty tables, sparse and mixed keys, escaped
strings and float formatting. Retail writes empty tables as arrays, omits
numeric keys from objects and formats floats with five significant digits.
Arrays with 20 entries also matched for ascending, descending and scrambled
insertion order.
Function, vector and process values do not serialize like retail and are not
normal JSON data. Additional save areas and data types still need tests.

`sysTime` reads the VM's millisecond clock on PS3. Its return type,
same-tick stability, extra-argument behavior and advancement matched retail.
Exact frame timing depends on the engine update loop.

`forAllProcesses` is a global on PS3, rather than a `Debug` method. Its
callback count, order, argument type, wrapper identity and return value matched
a two-process probe. A callback also receives the caller's `this` value, as
confirmed by a separate retail probe. Creating or terminating a process during the callback
also matched the tested iteration and later count. Invalid callback arguments
and other process-list transitions remain unverified.

`Logger.getOutput` and `getChangeID` use a 512-line native ring on PS3. The
local ring matches the tested direct writes, multiline wrapping, reset and
change-count behavior. Automatic engine log producers and the initial change
count remain incomplete. In the startup probe retail had change ID 3 and
included audio and splash messages; OpenEgg had change ID 0 and neither
message. The missing producers should be connected at their actual lifecycle
points rather than seeding the logger with startup values.
Missing script loads now add the same error text and change count as the PS3
logger for the tested paths. Other engine log sources remain incomplete.
File compilation errors also reach the ring. A duplicate-parameter error and
eight syntax errors matched the retail log file after path normalization.
Other error paths and parser cases still need testing.
One runtime-error probe exposed a gap: retail logs a null member-access
exception and call stack, while OpenEgg currently treats that lookup as null
and writes no exception to the ring. This needs a VM behavior and logger fix.
Enabling the exception experimentally also exposed repeated null accesses in
the local probe's game-update hook; that interaction needs investigation
before shipping.
Direct logger probes also cover null, mixed numbers, empty writes, line
breaks, vector2D formatting and the 63-byte boundary. Table, function,
process, raw entity and authored entity formatting also matched retail;
the entity ID was checked against each engine's getter before comparison.
Other object formats remain unverified.
For long continuations, the PS3 ring can overwrite the next slot; a 150-byte
probe now matches its observed output. OpenEgg bounds writes at the ring's
end, so any effects outside the retail allocation are not reproduced.
A 520-write probe matched retail's change count, first and last entries, and
all 512 exported slots after normalizing the output path.
Another full-ring comparison matched carriage returns, consecutive newlines,
trailing newlines and text split at 63 and 64 bytes.

`Logger.outputToFile` writes the 512 slots in ring order, including empty
lines, after logging the destination. A retail capture matched the local
file byte-for-byte after normalizing the platform-specific path. A missing
parent-directory probe also matched retail's result and log entry.

## Additional bindings

The bundled VM exposes the `sys*` functions globally. Their presence does not
establish retail parity. In particular, the PS3 `sysCollectGarbage` opens a warning dialog and
returns; the bundled implementation runs a collection. The other GC and
memory readings still need comparison against retail.

Global `tableCount`, `tableDuplicate` and `typeName` matched 17 retail
readings covering tables, shallow copies and common types. The local table
wrappers validate arguments that retail reads directly; malformed arguments
have not been compared.

`tableClear` is a global function in retail. OpenEgg now clears the supplied
VM table. Five ordinary clear and reuse readings match the retail probe;
malformed arguments and GC interactions have not been verified.
The retail scripts contain a `ConsoleProcess` that displays the logger ring.
The PS3 native console-open and close functions are disabled; the scripted
console's activation and platform-specific behavior need further tracing.
OpenEgg's F1 shortcut starts the supplied `ConsoleProcess` directly; it does
not change the PS3 native `GameSystem.openConsole` no-op. If the supplied
script calls an otherwise missing global `trace`, the shortcut provides a
no-op fallback. The console is a log viewer, not a command prompt.
Direct `Logger.logText` output has been checked in the scripted console.
The generated Courier atlas previously placed glyphs on the wrong rows; its
orientation is now corrected. This has not yet been pixel-matched to PS3.

Retail exposes the console-open and task-switch settings through `GameSystem`,
and logging through `Logger`. The PS3 console-open query always returns zero.
The task-switch flag round-trips, but its effect on task switching is not yet
implemented. `GameMonkeyScript.traceInfo` is a no-op on PS3.

The global memory-limit setters accept raw argument bits in the PS3 build.
Integer and float argument probes now match. VM memory sizes and collection
statistics still depend on the local allocator and remain unverified.
