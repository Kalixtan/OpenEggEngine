# GameMonkeyScript and Logger

The current headless regression run passes 16 retail comparisons covering
logging, script errors, reloads and process/entity callbacks. Startup logging
and the unexecuted post-update probe remain open below.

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
empty on both engines. A `doString` syntax error returns null and the calling
process continues on both engines; this now also matches after callback error
handling was added. A duplicate-parameter compiler error also left them
empty; parser errors carry source locations, while that compiler error does
not. Further error forms may need comparison.
Unterminated strings, invalid tokens and a function cut off at end of file
also matched retail's filename, line and column readings.
A `doString` syntax error followed by a runtime exception matches the retail
error-file readings and complete logger ring. The retail probe bypasses error
dialogs; without that patch, the emulator waits for a confirmation and the
monitor cannot finish. The earlier apparent timing difference came from using
the unpatched ELF, not a verified callback mismatch.
Paths containing `./`, `..` and repeated slashes retained their original
spelling and matched retail's filename and line readings.
The getters and clear method ignore extra arguments in the tested cases. A
successful script load after a syntax error leaves the recorded error intact
until cleared, matching retail.

`loadScript` caches successfully loaded files. The force argument and
`setAlwaysReloadScript` matched retail in ten readings, including setting
the flag before a file exists and converting float flags.
Both reload bindings also match the tested vector arguments: retail reads the
raw first component, including the sign bit of negative zero. The extended
retail capture covers the earlier float readings that were absent from the
original baseline.
An exception while executing a loaded script now reaches the calling process's
logger without stopping that process; the tested log and error getters match.
If a compile error follows that exception in the same call, retail groups both
under the compile error. The combined log and error getters now match too.
The reverse order also matches. A script that compiles but raises at runtime
is cached on both engines, so a second ordinary load does not execute it again.

The plain and compressed JSON file writers queue data until
`SAVEDATA_SaveAll`. A nested table round trip matched retail in 13 readings.
The refreshed capture also confirms that neither file can be loaded before
the save, for 14 matching readings including the completion marker.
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
Function, vector and process values are not normal JSON data. Retail skips
them when writing arrays; all three tested saved arrays now match OpenEgg.
Object members containing these values still differ: retail skips the value
while writing, which can affect subsequent members; OpenEgg writes null.
A retail probe containing only an unsupported object value saved `{"bad"}`,
which is not valid JSON. OpenEgg keeps the file readable in that case.
Additional save areas and data types still need tests.

`sysTime` reads the VM's millisecond clock on PS3. Its return type,
same-tick stability, extra-argument behavior and advancement matched retail.
Exact frame timing depends on the engine update loop.

`forAllProcesses` is a global on PS3, rather than a `Debug` method. Its
callback count, order, argument type, wrapper identity and return value matched
a two-process probe. A callback also receives the caller's `this` value, as
confirmed by a separate retail probe. Creating or terminating a process during the callback
also matched the tested iteration and later count. Other process-list
transitions remain unverified. With live processes,
`forAllProcesses(17)` crashed the retail emulator at `0x001af5bc`, reading
address `0x11`; OpenEgg instead raises a script error. The PS3 Ghidra trace
shows the argument payload being dereferenced without a type check. Other
invalid arguments and the behaviour with an empty process list are unverified.
When two callbacks fail, iteration and the caller continue on both engines;
their complete exported logs and error-file readings now match as well.

`Logger.getOutput` and `getChangeID` use a 512-line native ring on PS3. The
local ring matches the tested direct writes, multiline wrapping, reset and
change-count behavior. The PS3 constructor starts the change ID at 1; OpenEgg
now does the same. Automatic engine log producers remain incomplete. In the
startup probe retail had change ID 3 and included audio and splash messages;
OpenEgg has change ID 1 and neither message. The missing producers should be connected at their actual lifecycle
points rather than seeding the logger with startup values.
The PS3 trace places the audio message after successful FMOD software-channel
configuration, and the splash message after the native intro completes, before
Dirac setup. OpenEgg uses SDL audio and does not have those same startup stages;
emitting the messages unconditionally would report events that did not occur.
A separate retail probe confirmed that `getOutput` returns a 513-entry snapshot:
512 indexed strings and `size`. Mutating an earlier snapshot does not alter the
ring or later snapshots; reset also leaves previously returned tables intact.
Missing script loads now add the same error text and change count as the PS3
logger for the tested paths. Other engine log sources remain incomplete.
`Audio.unloadAllSounds` now writes its retail warning to the logger. A PS3
comparison matched its null return, change count and both wrapped log slots.
`GameSystem.TemporaryStorageCopy` ignores script arguments and writes an empty
native payload. Four copy readings match retail. Paste after that empty copy
raises a script exception on both engines; a native nonempty payload path has
not been implemented or tested in OpenEgg.
Missing JSON and XML data files leave the logger unchanged on both engines in
the tested cases, although OpenEgg also prints a diagnostic to stderr.
The same is true of a missing sound file; retail's traced FMOD allocation
warnings apply to different failure conditions.
The JSON file loader now retains fields parsed before malformed input, as in
the tested retail cases. An empty file returns null. Loading the scalar values
`42`, `0` and `-1` crashed the retail emulator in isolated probes. The reported
address is the integer parser callback at `0x00011b58`; the invalid context
pointer's origin and the full range of affected inputs remain unverified.
The string loader also matches the tested malformed inputs, but returns an
empty table for an empty string. The scalar string `42` hit the same retail
emulator crash as the file probe.
The XML file loader's string-conversion flag also matches the tested vector
arguments, including zero and negative zero in the first component.
XML and JSON file loaders also match a vector area argument whose first
component has the raw bit pattern for the game-data area.
File compilation errors also reach the ring. A duplicate-parameter error and
eight syntax errors matched the retail log file after path normalization.
Other error paths and parser cases still need testing.
An automatically loaded process script's compile error and a missing process
script's messages also matched the retail log. Processes whose script is
missing or fails to compile now match retail's handle, empty table,
initialization, lookup and termination in the tested cases. Other failed-script
lifecycle cases still need testing.
An invalid operation during process-script autoload now logs under the process
factory, matching the tested retail log and error-file readings.
When it occurs before the factory is defined, the tested log instead identifies
global scope, as on retail. The resulting empty process also matched retail's
initialization, lookup, running state and termination in the tested sequence.
Pending callback errors are grouped into that global-scope log on both engines.
Missing and malformed entity scripts also produced matching logger output and
error-file readings in retail comparisons.
When an entity factory returns an integer, float, string, explicit null or
implicit null, both engines return a disabled `ENTITYBASE` with a table
containing `PhysicsData`. The zero-return case also matches logger output.
An invalid-operation exception in the factory also keeps the entity and now
matches retail's full exported log and error-file readings. Other exception
and return types need separate verification.
Runtime errors during automatic loading of the entity script also match the
tested factory log and error-file readings.
When a factory returns a table after nested callback errors, the tested entity
does not receive update callbacks on retail or OpenEgg. Other entity callbacks
after this failure remain unverified.
If the error occurs before the factory is defined, the tested retail case keeps
a disabled entity with default physics data and logs the error in global scope.
The same global-scope batch also matches when callback errors are already pending.
An invalid operation in the entity's `constructor` likewise keeps the entity
and matches the retail log and error-file readings. The tested entity receives
no updates after that constructor fails.
An exception in `configure` now retains its calling script's stack frames
across the native wrapper; its log and change count match the tested PS3 case.
With two additional calling functions, the full log also matches and execution
stops at the failing call on both engines.
An invalid operation in an enabled entity's `update` now reaches the logger;
the exported log, change count and error-file readings match the PS3 probe.
The tested entity receives no further update callbacks after the exception.
When the update callback comes from another file, the log uses the entity
factory's file, as confirmed on retail.
A visible entity's draw exception now logs once and disables its later script
callbacks. The full logger ring and update/draw counts match retail; a
non-failing draw control also matches.
A static-draw exception now follows the same error handling; its full logger
ring and callback counts match retail, as does the non-failing control.
The `drawAlpha` control did not run automatically on retail, including with a
normal `draw` callback present. OpenEgg no longer calls it every frame, and
the tested ordinary-entity, player and transparent controls now match. An
explicit script call runs it once on both engines; its error log also matches
and entity updates continue. Other dispatch conditions need further tracing.
The renderer's `0x0004c22c` virtual call traverses the process list, so its
matching vtable offset does not establish when entity `drawAlpha` runs.
An earlier entity update error suppresses subsequent normal, static and alpha
callbacks in the tested cases; all three complete error logs match retail.
Setting the entity draw list to transparent did not cause the retail control
to invoke `drawAlpha`; that setting alone does not explain the missing call.
An ordinary entity's `preDraw` is not dispatched on retail; OpenEgg now skips
it too. The PS3 player constructor separately caches `preDraw`, but a test
player did not invoke it. The scanned player code writes the cached slot but
has no direct read; OpenEgg no longer dispatches it. Indirect access and other
player states remain unverified.
The `postUpdate` exception probe did not execute its callback on retail, so it
does not verify exception handling. In a control with entity updates enabled,
the configured entity received 22 updates and no post-updates on retail;
OpenEgg now matches. The PS3 game loop traverses the manager's player list for
post-update callbacks, rather than all entities. A player control produced 20
post-updates on both engines, beginning after its second update. An explicit
entity-manager flush makes both start after the first update and match 21
callbacks. A player post-update exception logs once and disables later script
callbacks; its complete log and callback counts match the retail probe.
When that callback tags its player for deletion, the log still contains its
script filename; deleting and flushing before the error leaves it empty.
Both complete logs now match retail.
Separate probes confirm post-update still runs for a disabled, frozen or
no-update player, and when global entity updates are disabled. Those cases now
match retail. A pause/resume probe also matches its callback and monitor counts.
The PS3 process dispatcher starts at the pause process and continues through
later processes; OpenEgg now follows that ordering for update and post-update.
Null member access, null indexing and null arithmetic now raise exceptions as
they do on retail. This also applies when the access is inside `?`; the
operator checks the result, not the receiver. The tested errors matched the
retail logger ring and change count. Ordinary existence checks also matched.
Previously suppressed null errors may now surface in levels with incomplete
entity setup; the tutorial and the `vic1_ver2` boot probes showed no script
exceptions, but other levels still need checking.
Invalid binary operations in process initialization, update, post-update,
pre-draw and post-draw now reach the logger. The probes matched retail's full
exported ring and change count.
The same comparison passes for process constructors, destructors and the
entity-deletion callback, including a constructor called from another process.
An exception in the process factory also logs under the retail global-function
heading and leaves an initialized process with an empty table in the tested
case.
The PS3 trace queues the operation error separately, records the source line,
then appends the queued errors and call stack before the process forwards the
log. The tested exception increments the logger change ID by eight. OpenEgg's
VM keeps its detailed source information on stderr while the logger uses the
retail release's stripped debug details. Other exception types and process
callbacks remain unverified. Ordinary process callbacks preserve earlier VM
entries. Nested process and entity factory failures instead group pending
callback errors under the factory heading, matching the tested retail logs;
more nesting needs testing. Successful nested process and entity factories also
group pending callback errors under their own headings in the tested cases.
Fresh retail captures also match the duplicate-parameter result and the
float reload-flag readings added after the original captures.
The local test fixture's repeated game-update null errors came from running
hooks before registration. Retail waits for `GAME_RegisterFunctionCallbacks`;
OpenEgg now does too. Update and post-draw timing matched the registration probe,
and the tutorial boot smoke test passed. Pre-draw now runs before process
pre-draw, matching the retail order probe. Cached callbacks remain active until
re-registration in the tested replacement case.
An exception in the registered update hook now matches the retail log,
change count and error-file readings.
Pre-draw and post-draw errors in the same frame are grouped in the tested
retail log; OpenEgg now matches that batch. A pre-draw error also matches when
no post-draw callback is registered. Other missing-hook cases remain unverified.
After a game pre-draw error, the tested process consumed the pending error and
stopped receiving script callbacks while remaining running and initialized.
Its later update and post-draw readings now match. A process's own update error
also stops subsequent script updates in both engines.
A process's own pre-draw exception likewise stops later update and post-draw
callbacks in the tested case, while its native process stays alive.
The tested post-draw exception also stops later process updates.
The same holds for the tested process post-update exception; it is logged once.
A process constructor exception also suppresses its script init and updates,
while native initialization completes and the process remains running.
An exception inside init likewise leaves the tested process initialized and
running, but prevents subsequent script updates.
The same gate applies when a factory returns a table after nested callback
errors: retail keeps the process but skips its script init and updates.
An entity-deletion callback exception also stops later updates in the tested
sequence; its exported log matches retail. A keyboard press callback exception
is logged and stops subsequent process updates and release callbacks in the
headless retail and OpenEgg probes. Separate key-repeat and key-release error
probes also log the error and stop subsequent process updates on both engines.
A focused process's key-press exception behaves the same in the tested case.
Entity key-press and key-release exceptions are now logged and stop later
entity updates, matching the tested retail cases. Both complete 512-slot
logger snapshots also match after normalizing the output path.
Collision, pre-solve, touch and separation exceptions log and disable later
entity script callbacks; all four tested error logs and counts match retail.
For both tested creation orders, the other colliding entity still receives its
collision and later updates, matching retail.
A collision callback defined in another file is logged under the entity's
script on both engines. If the callback deletes and flushes its own entity
before failing, retail logs an empty filename; OpenEgg now matches. Merely
tagging it for deletion retains the filename in both tested cases.
OpenEgg also avoids updating callback state after the entity has been deleted.
Draw and update callbacks that delete and flush their own entity before failing
also log an empty filename on retail and OpenEgg. The emulator crashed after
each retail error, so only the output before the crash was compared; the crash
causes are not yet known.
An input callback that deletes and flushes its entity also logs an empty
filename before the retail emulator crashes. OpenEgg matches that error text;
the crash cause and complete retail log remain unverified.
An earlier replacement probe without another reference to the old callback
hit a PS3 emulator access violation; its precise cause remains unverified.
Direct logger probes also cover null, mixed numbers, empty writes, line
breaks, vector2D formatting and the 63-byte boundary. Table, function,
process, raw entity and authored entity formatting also matched retail;
the entity ID was checked against each engine's getter before comparison.
Float formatting also matches the tested exponent boundaries, largest finite
float, subnormal value and vector containing negative zero.
Draw-list and colour object formatting also match the tested retail readings.
Physics-data and physics-body formatting match too; the body uses `<ref 9>`
and reports type `ref` and ID 9. Its tested invalid-operation error also matches
the complete retail logger ring.
Live collision and shape-collision references also match retail's `ref` type,
IDs 10 and 11, and logger output. Invalid-operation probes for both now match
the complete retail error log.
Effect chains and effects now report type `ref` and log as `<ref 12>` and
`<ref 13>`, matching the tested retail values. Their `typeId` values also
match. An invalid operation on an effect chain matches the complete retail
error log and reports its operand as `ref`.
Process handles now return retail's type ID 71; raw and authored entity
handle IDs also match the tested retail readings.
Other object formats remain unverified.
Numeric formatting also matches for small and large exponents, rounding,
negative zero, the minimum integer and a vector using exponent notation.
For long continuations, the PS3 ring can overwrite the next slot; a 150-byte
probe now matches its observed output. OpenEgg bounds writes at the ring's
end, so any effects outside the retail allocation are not reproduced.
A 520-write probe matched retail's change count, first and last entries, and
all 512 exported slots after normalizing the output path.
Another full-ring comparison matched carriage returns, consecutive newlines,
trailing newlines and text split at 63 and 64 bytes.
An additional snapshot probe matched mixed UTF-8 arguments, tabs and literal
percent signs. Retail treats log lines as format strings during export: a
tested `%%` is written as `%`, while the snapshot keeps both characters.
OpenEgg also matches the tested width, precision and alignment for percent
conversions. Widths are capped at 100,000 locally. A line containing `%s %d`
crashed the retail emulator during export; a plain-text control completed.
Other format specifiers and the exact cause of that crash remain unverified.

`Logger.outputToFile` writes the 512 slots in ring order, including empty
lines, after logging the destination. A retail capture matched the local
file byte-for-byte after normalizing the platform-specific path. A missing
parent-directory probe also matched retail's result and log entry.
The PS3 binding dereferences the filename argument without checking its type.
Passing null crashed retail in the emulator; OpenEgg warns and raises a script
error instead. With no argument, one retail probe wrote to `outputToFile` and
continued, while OpenEgg raised an error. The PS3 trace reads an unchecked
stack value in that case, so the filename is not established as a default.
Calling the same function through a local alias without arguments wrote the
candidate filename `once` and then crashed the retail emulator, confirming
that the observed no-argument result depends on call context.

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
The task-switch flag round-trips, but OpenEgg does not act on it and its effect
on retail task switching is unverified. The PS3 getter and setter access a byte at offset 0x4c in the game
system; the setter tests raw argument bits, so negative float zero enables it.
The PS3 getter is the only direct byte read of that offset in the scanned
game-system code; indirect or wider reads have not been ruled out. With no
setter argument, one retail call continued and set the flag, while OpenEgg
raises a script error. The retail binding reads an unchecked stack slot in
that case, so its value is not established as a stable default. A further
probe called it after both zero and one, then called it again: all three
returned one in two retail runs. This still does not establish the value for
other stack layouts, so OpenEgg keeps its argument check.
Seven integer, float, null and extra-argument readings match retail.
String, table and function arguments also match. For vectors, retail reads
the raw bits of the first component; zero, negative zero, nonzero X and
nonzero Y probes now match OpenEgg.
`GameMonkeyScript.traceInfo` is a no-op on PS3.

The global memory-limit setters accept raw argument bits in the PS3 build.
Integer and float argument probes now match. VM memory sizes and collection
statistics still depend on the local allocator and remain unverified.
