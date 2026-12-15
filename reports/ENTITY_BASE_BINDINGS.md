# Entity and EntityBase bindings

`Physics.raycastOne` checks its seventh argument against a fixture's collision
mask; its eighth checks fixture categories. OpenEgg previously checked the
seventh against fixture categories, so the tutorial SnareLaser could miss the
player. A PS3/OpenEgg probe matches 8/8 readings for both filters, including
player category 4 and danger mask 8. The existing ray and moving-ray probes
match their saved readings (69/69 and 384/384). This verifies the filter, not
the complete tutorial gameplay path. Run
`python3 tests/physics/compare_laser_raycast_filter.py`.
An additional editor fixture ran the supplied SnareLaser update against a
player-category target and intercepted its kill callback: both engines reported
three hits. The retail fixture later raised a script error, and the callback
was intercepted, so this does not verify player death or the full tutorial.
Another forced editor fixture used the real player and unmodified kill
callback. Both engines reported the player alive and killable before the
laser update, then dead afterward. The fixture manually enters a playable
state and positions the player; it later raises a script error, so normal
tutorial play and its subsequent respawn remain unverified. Run
`python3 tests/physics/compare_tutorial_laser_player.py` with the private
fixture and PS3 log present.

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
A new retail probe confirmed `PHYSICSTYPE_MULTIBODY` is 0, not 1. OpenEgg
now exposes 0. Creating an authored entity with the constant, creating a body
and freezing it match all 7 probe readings.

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
pending further tests. A further headless comparison matches 9/9
readings through creation, freezing, manager flush, ID lookup and deletion;
freezing preserves the entity in the manager until it is tagged for deletion.
A sensor-contact probe also matches 7/7 readings: contacts remain queryable
while frozen, separate and re-enter normally, and persist after re-enabling.
An additional 11/11 comparison verifies touch callbacks on both entities across
separation and re-entry while one entity is frozen.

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

## Entity auto-removal compatibility

The retail `ENTITY` method table at `0x4225e4` contains 38 entries; none is
`setIsAutoRemove`, `setIsAutoRemoveStranded` or `setIsDeletable`. A paired
probe confirms all three method-existence checks return 0 on retail. OpenEgg
now leaves them unbound and accepts the observed null calls in strict mode.
All 9/9 paired readings match, including calls returning null and a tagged
entity being removed after a flush. This probe does not establish automatic
removal behavior for every entity lifecycle.

`Platformer_EntityBase_Install` supplies a separate script-level
`setIsDeletable`; it stores the requested value. This is not the native
`ENTITY` method tested above. The ignored probe and captures are
`tests/physics/entity_autoremove_probe.gm` and
`networking/agent-work/middleware/pool-hook/entityautoremove-*.log`.

## Callback cache

The retail `Entity.refreshFunctionCache` wrapper at `0x9c460` checks the
native object type and invokes a virtual method. The method and its complete
cache contents remain untraced. OpenEgg currently refreshes its
`onMusicTrigger` handle only. The supplied `EntityBase.gm` also calls the
method after replacing collision callbacks; OpenEgg's physics dispatcher
currently looks those callbacks up dynamically. Whether that differs before
or after a refresh needs a focused comparison.

`Process.refreshFunctionCache` is currently a no-op in OpenEgg. The menu
scripts call it after changing process behavior; its retail effect is still
unverified.

## Telescope defaults and ownership

The PS3 constructor at `0x1c0b1c` initializes segment width and height to
0.61 and segment count to 32. OpenEgg now uses those defaults; the paired
headless probe matches 6/6 readings, including the default count. Retail's
`clearTelescopes` resets the owner's telescope collection at `0x1c0c9c`.
OpenEgg now retains and reuses the owner's slots after clearing. In a paired
probe, an old handle sees the replacement's segment count on both engines;
all 12/12 lifecycle and raycast readings match. In this probe the original
collision body remains visible to raycasts after clearing and reusing the
slot; OpenEgg now retains it as well. A separate 13-reading probe keeps the
handle alive while deleting its owner: retail removes the collision body, and
OpenEgg now does the same during entity teardown. A two-owner probe matches
13/13 readings across clearing, reuse and deletion of each owner; native
collection reallocation remains unverified.

The retail extension update at `0x1c145c` truncates the segment count instead
of rounding to the nearest integer. OpenEgg now follows that rule: a headless
sweep from -50% to 150% matches 11/11 saved retail readings. This covers the
tested four-segment setup, not every collision configuration.
The direct segment-count setter at `0x1c1558` updates the same segment flags;
it clamps the effective count to the available segments. A later extension
update replaces that setting. OpenEgg now follows both behaviors, and the
combined retail probe matches 15/15 readings.
An axis-aligned raycast sweep also matches 25/25 readings at zero, quarter,
half and full extension. Rotated geometry and contact response need separate
checks; the current probe does not establish their parity.

Calling `getNumberOfSolidSegments` on an unconfigured telescope faulted in
one retail emulator probe at `0x1c8804`. Its boot log was overwritten by the
subsequent run, and the exact prerequisites have not been established; no
general crash warning is asserted from this single case.
The fixture and logs are ignored under `tests/physics/telescope_probe.gm` and
`networking/agent-work/middleware/pool-hook/telescopeprobe-*`.

