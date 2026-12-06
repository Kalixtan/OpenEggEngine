# Entity and EntityBase bindings

The PS3 `freeze` wrapper at `0x9a6d8` calls `0xc0a18`. That function removes
eligible physics and update registrations, removes owned animations from their
manager, and resets each physics body's motion and sleep state. The entity
creation path at `0xc3334` selects raw or named construction, reports failed
factories and queues successful objects. These paths were retraced in Ghidra;
the edge cases below remain open.

The mixer ID and channel ID queries return sorted integer-list snapshots. A
channel query for an unknown mixer creates an empty mixer; retrieving mixer
parameters also creates a missing mixer and channel. Clearing the mixer leaves
previously returned lists intact. Both step dimensions are `0.61` on PS3.
The retail comparison matched 62 observations covering those cases and both
step getters.

`EntityManager.createEntity` now leaves physics data absent on raw entities
created with a nonzero physics type, as the PS3 constructor does. A retail
comparison matched 59 observations across raw and authored creation, including
zero, positive and negative physics types. Creation, flush, deletion and an
unknown entity type also matched. Non-table script factory returns matched the
existing retail capture.

The authored nonzero-physics cases need more investigation: the retail probe's
`!= null` result matched OpenEgg, but a separate type check returned
`MULTIBODYPHYSICSDATA` where OpenEgg returns null. In the traced constructor
(`0x000bf9b4`), only physics type 0 assigns the pointer at entity offset
`0x2c`; a nonzero type can leave old allocation contents there. Freeze
(`0x000c0a18`) tests that pointer for null and reads its `+0x48` byte. In one
unmodified PS3 run the pointer was `0x68742f32` and the byte read faulted at
`0x68742f7a`. The allocator at `0x000b3de8` recycles blocks without
clearing their contents; the neighboring bytes in the captured entity contained
fragments of text. At `0x000c0a30`, freeze loads the field; `0x000c0a4c` reads
its `+0x48` byte after checking only that the pointer is nonzero.

Freezing the synthetic `LifetimeProbeEntity` created with types 1, 2 and -1
faulted in the PS3 emulator, including an immediate call and a run after other
allocations; the type-0 control completed. OpenEgg continues safely in the
no-physics probe. Before calling freeze, live memory snapshots from the
unmodified executable showed the authored type-1 object's pointer was
`0x68742f32`; the same authored type-0 control had `0x3003e420`, and a raw
type-1 entity had a null pointer and froze successfully. These are observations from isolated runs,
not fixed addresses or a guarantee of future allocation contents. Because the
uninitialized pointer depends on allocation contents and the named entity's
factory path, these observations cannot prove every nonzero-type call will
crash; no general crash warning is emitted.

Freeze comparisons match retail for multiple bodies, fixed-rotation velocity,
repeated freezes, drawing, update removal during an entity callback, and owned
animation pause/resume. Other manager interactions remain on the missing list
pending further tests.

On 17 December 2026, the existing freeze and factory comparisons were rerun:
seven freeze suites and four factory suites matched their saved PS3 readings.
The separate no-physics probe could not complete on retail: raw-entity freeze
completed, then the authored entity faulted reading `0x68742f7a`. Its partial
capture is retained for investigation; it is not counted as a passing test.
An additional PS3 comparison matched five update-count readings for freezing
before enable, disabling after freeze, and resuming via `setIsEnabled`.

The PS3 registers no `setDoesRotationResponse` method on either physics type.
OpenEgg now leaves it unbound, and strict mode accepts that known retail null
call. Eight retail comparison readings match. Fixed rotation remains available
through body creation, including the freeze case above.
