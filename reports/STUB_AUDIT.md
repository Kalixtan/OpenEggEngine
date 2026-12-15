# Stub and missing-function audit

## Refresh: 2026-12-17

The current headless checks passed for the no-space guard; texture unload
handles and paths; task-switch flag values; entity freeze transitions and
factory modes; logger snapshots; and nine audio-pool and PCM accounting
suites. These are focused tests, not proof of complete parity. The historical
tables below describe earlier revisions and should not be read as current
status where superseded by this section.

`Audio.startRecording`, `stopRecording` and `isRecording` match five fresh
headless PS3 readings: both calls return null and the recording flag remains
zero. The retail helpers are empty; no implementation change was needed.

`GameSystem.resetSimulationTimer` now refreshes the desktop frame clock as
well as sequencer countdowns. The PS3 trace shows a second clock reset and
two private fields; their desktop equivalents remain unverified. The 8/8
and 10/10 sequencer probes and a headless tutorial boot pass; they do not
directly verify the wall-clock reset.
The follow-up PS3 trace resolves the second clock: `0x16a38` reads system
time, returns the elapsed interval and updates the clock; `0x16d8c0` uses that
interval for sequencer countdowns. A long-frame probe showed a retail/OpenEgg
mismatch. OpenEgg now uses elapsed time in normal runs, and the probe matches.
Fixed-step runs retain deterministic sequencer timing; `GE3_TEST_REAL_CLOCK=1`
lets a headless probe exercise the elapsed-time path. A combined busy-frame and
reset probe matched all five retail markers, including the next sequencer step.
A direct instruction scan found writes to the two private reset fields in the
constructor and reset helper, but no direct reads; indirect access remains
possible. This is scoped test coverage, not proof of all timing edge cases.

`Video.unloadAllTextures` now retires cached manager entries while preserving
held handles. A headless PS3 comparison matches 15 readings, including
reacquisition, unloading a retired handle, loading another texture, and repeating the reset. Other
texture-manager paths remain unverified; the older no-op finding below is
historical.
An additional comparison matched eight readings for managed loads, path-based
unloads and held handles across a reset. A new cross-area probe found that unloading
one retired handle incorrectly invalidated another handle for the same
resource. The PS3 wrapper replaces only the argument reference; OpenEgg now
does the same. The older unload probes still pass. The new probe also found
a missing-texture fallback mismatch. Failed loads now retain a cache entry and
report invalid while preserving the fallback image. The missing-texture probe
matches 11/11 readings, including null dimensions after unload; the cross-area probe matches 16/16, and the earlier unload
probes still pass. These cover sampled manager and handle-lifetime paths.

Save cancellation now sets a worker cancellation flag and returns the traced
`0x40` status for an active cancelled batch. Four PS3 runs of the same
immediate-abort probe returned `2`, `2`, `64`, and `2`; the worker may start
before or after the abort. OpenEgg returned `64` in five local runs. Both
outcomes occur on retail, but scheduling and cancellation side effects need
further comparison; this probe is not a deterministic parity score.
The retail stat callback checks missing files before the transfer callback
checks cancellation. OpenEgg now preserves that order. In one active-abort
capture, both missing-file tickets matched retail's error and unfinished
flags. The probe reports an inconclusive result if the worker never overlaps
the abort; other cancellation timings and ticket types remain unverified.
The PS3 write callback does not check the load-abort flag. OpenEgg no longer
interrupts queued writes for that flag. An isolated active-abort probe matched
five retail readings: status `64` with both write tickets completed without
error. The test uses temporary save directories.
Another active-abort capture matched seven readings for two missing-file size
requests: both completed without error and returned size zero. One local run
was inconclusive before a later run observed an active abort.
An isolated mixed write/missing-load capture matched five readings. A further
probe seeds an existing 16-byte file and aborts a batch containing that load
and a missing load. Three retail captures reported the existing ticket as
unfinished; one local capture reported it done. Both reported status `64`,
size 16 and a missing-file error for the other ticket. Whether this difference
is transfer scheduling or a callback-order bug remains unresolved; do not
count this case as passing.
A later local run produced an unfinished ticket and matched the retail
capture; two other runs did not observe an active abort. The test does not
yet control the transfer stage and cannot establish which timing caused the
earlier difference.
To hold the workers in the stat phase, a separate probe queues 128 missing
file-size requests before an existing and a missing load. The PS3 capture and
three OpenEgg runs matched eight readings: all 128 size tickets completed with
size zero, the existing load remained unfinished with size 16, and the missing
load retained its error. This covers cancellation before transfer, not during
or after a transfer.
A 128-load probe produced 0, 103 and 0 completed tickets across three retail
runs of the same script. In each run the completed tickets formed a prefix;
all 128 sizes were 16 and no ticket had an error. Four OpenEgg runs matched
those stable observations, each with zero completed tickets. The completion
count is reported but excluded from scoring because retail itself varies.
The probe validates its script hash and rejects missing completion counts.
A delayed version also captured partial transfers on both engines: retail
completed 24, 60 and 101 tickets across runs, while a local run completed 14.
The stable ticket flags, sizes and ordering matched. A separate partial-transfer
probe verified that a completed JSON load retained its contents after abort on
both engines; retail completed 25 and 56 tickets, and OpenEgg completed 8.
Completion counts are excluded only because they vary between retail runs.
An isolated inactive-abort probe matched 11 PS3 readings: aborting with no
request and after a completed write did not cancel that write or a subsequent
16-byte load. The temporary test saves were not written to the user's save.
A delete probe matched 11 retail readings when cancellation occurred before
transfer: the delete ticket remained unfinished and the file remained intact.
Later retail captures deleted the file before cancellation, consistent with
the transfer callback ordering. The retry setup reseeds the file each time.
The no-space binding queues the desktop popup on the main thread and returns
`1`; its PS3 dialog probe did not complete headlessly. A later Ghidra trace
found one guard write and no other direct accesses to that global. OpenEgg
now shows the popup once per run and uses the requested byte count in KiB.
The traced worker wait shows retail waits for the dialog task before returning.
OpenEgg shows its desktop popup before the script call returns. A headless
local check verifies the one-shot guard, return values and ordering. RPCS3
stalls at the system dialog headlessly; the desktop popup is platform-specific.
A headless retail comparison of `SAVEDATA_resetLastRequests` matched eight
readings: resetting a completed batch clears its ticket error and done flags,
and the following process call succeeds. This covers one completed batch,
not resetting while a worker is active.
Retail checks the `SAVEDATA_setSaveSystemSafe` flag and manager state before
leaving its main loop. OpenEgg now defers shutdown until the flag is set and
the request is processed. Headless local checks cover both conditions. A retail
quit probe used an invalid native receiver and crashed, so it is not a retail
comparison; the exit gate is supported by the Ghidra trace.

The current simple-body scan found 148 candidate registrations; 54 match names
in the recovered retail wrapper index. Their wrappers were retraced against
the Ghidra server. This scan misses complex stubs, generated bindings and
registration paths, and a wrapper can delegate real work to a helper, so the
counts are candidates rather than verified missing functions. The raw scan and
trace are in the ignored `networking/agent-work` directory.

The root missing list now includes the previously recorded save-cancellation,
no-space-dialog, texture-unload, timer and audio-pool gaps. The old priority
table below predates the current physics bindings: `getBodyBBox`, `getBodyIndex`,
`getEntitiesJoinedToMe` and `getNearestCollidingEntity` are now registered.
Their presence alone does not establish parity.

Source scan: 2026-12-14. This is a starting inventory, not proof that every missing implementation has been found. A constant result or empty body can be correct retail behavior. Trace each candidate before changing it.

## Priority

| Priority | Area | Finding |
| --- | --- | --- |
| 1 | Audio memory accounting | `Audio.getFreeMemory` reports free space from an experimental retail-style audio pool model; some allocation paths and timing remain incomplete. |
| 1 | Save operations | `SAVEDATA_abortLoad` and `SAVEDATA_showNoSpaceOnMediaDialog` omit retail manager behavior; these need an appropriate worker and dialog integration. |
| 2 | Entity and physics integration | Retail's entity auto-removal compatibility calls are unbound and return null; OpenEgg now matches the tested calls and method checks. Body `getShape` is a retail no-op; `putToSleep` belongs to the multibody data type. |
| 1 | Missing retail entries | `getBodyBBox`, `getBodyIndex`, `getEntitiesJoinedToMe`, `getNearestCollidingEntity` have retail addresses but no matching names in `src/bindings`; check actual owner and alternate registrations before calling them unbound. |
| 2 | Audio | `Audio.getDefaultBaseNote`, `isRetriggering`, and `getRetriggerTime` read manager fields in retail but return constants locally; trace initialization and possible writes. Recording and retrigger setters are retail no-ops. |
| 2 | Rendering | Video buffer clears, render-buffer and scissor methods use inert or fixed handlers. Some are documented PS3 no-ops or superseded paths; trace individually. |
| 2 | Runtime | `GameSystem.resetSimulationTimer` now resets sequencer countdowns but still lacks native wall-clock and accumulator behavior. The infinite-loop flag is stored; its consumers remain unverified. `flushProcesses` matches retail. |
| 3 | Input and platform services | Touch, device speaker, trophies, store, PSN and other platform APIs have missing desktop backends or fixed responses. Distinguish PS3-native stubs and platform-only paths. |
| 3 | Compatibility globals | Eight texture globals are inert/fixed. Source notes some are absent from the binary; verify registrations before treating as retail gaps. |

The older `docs/api/retail_missing.tsv` is stale: `PHYSICSSHAPE.getExteriorDir` is now implemented in `src/bindings/physics_body_bindings.cpp`. Its other four rows need owner verification against `src/core/retail_symbols.inc`.

## Confirmed or documented deliberate no-ops

- `SEQUENCER_SetMasterPulse`: the saved PS3 Ghidra trace identifies its native helper as a return-only function.
- `physicsShape.dummy`: source records a PS3 instruction-level trace showing an immediate return.
- `AnimationModule.unloadAnimation`: source states that the retail wrapper leaves the live object and cache intact.
- `Input.getIMEResults`: source records the PS3 function returning integer zero.
- `Video.plotVertex`: source records no geometry side effect in its PS3 helper for valid forms; it is not included in the simple-body scan below.

These statements are based on the cited source comments and saved trace; they are not fresh retail captures.

## Saved PS3 trace comparison

These classifications use saved read-only traces of the PS3 project, not the
other port. A match describes the stated behavior only; parameter errors,
temporary ownership, and other edge cases may still differ.

| Functions | Finding | Evidence |
| --- | --- | --- |
| `Audio.getFreeMemory` | **Mismatch:** PS3 sums its sound-pool free list; OpenEgg reports its modeled pool free space. Some allocation paths and timing remain incomplete. | `networking/agent-work/audio-default-bindings-audit.md` |
| `SAVEDATA_abortLoad` | **Tested:** Active cancellation, ticket outcomes and transfer ordering match the sampled retail cases; completion counts depend on worker timing. | `networking/agent-work/savedata_storage_audit.md` |
| `SAVEDATA_showNoSpaceOnMediaDialog` | **Adapted:** PS3 waits for a guarded dialog worker; OpenEgg displays a guarded synchronous desktop popup. The platform dialogs differ. | `networking/agent-work/savedata_storage_audit.md` |
| `Audio.unloadAllSounds` | **State effect matches:** retail logs a warning and does not unload. | `networking/agent-work/audio-default-bindings-audit.md` |
| `Audio.startRecording`, `stopRecording`, `isRecording` | **Traced match:** retail helpers do nothing and the getter returns false. | `networking/agent-work/audio-recording-retrigger-audit.md` |
| `Audio.startRetriggering`, `stopRetriggering`, `setRetriggerTime` | **Normal-call side effects match:** retail helpers are empty; argument conversion is omitted locally. | `networking/agent-work/audio-recording-retrigger-audit.md` |
| `Audio.isRetriggering`, `getRetriggerTime`, `getDefaultBaseNote` | **Unverified:** retail reads manager fields. Their initial values and all possible writes are not established. | `networking/agent-work/audio-recording-retrigger-audit.md`, `networking/agent-work/audio-default-bindings-audit.md` |
| `Video.setScissorBox`, `enableScissorBox`, `disableScissorBox` | **Valid-call state effect matches:** retail helpers are literal returns; local wrappers omit native argument reads. | `networking/agent-work/render-retail-trace.md` |
| `Video.createRenderBufferTexture`, `getRenderBufferMode`, `getRenderBufferModeTextureID`, `getPostProcessTexture` | **Traced return values match:** retail returns the same `-1` or null sentinel. | `networking/agent-work/render-retail-trace.md` |
| `Video.destroyAllRenderBufferTextures`, `destroyRenderBufferTexture`, `beginRenderBufferTexture`, `endRenderBufferTexture`, `useRenderBufferInShader`, `deactivateShaders`, `appendToPostProcessDList` | **Valid-call state effects match:** retail performs empty helpers or discarded lookups. Some temporary ownership and argument handling are omitted locally. | `networking/agent-work/render-retail-trace.md` |
| `SAVEDATA_showOsMsgDialog` | **Traced match:** PS3 wrapper returns immediately. | `networking/agent-work/savedata_storage_audit.md` |
| `ParticleManager.flush`, `deleteAllParticles`, `getNumParticles` | **Limited match:** retail manages actual lists, but its traced factory returns null; a paired empty-manager probe matched 16/16 markers. Nonempty-list behavior is not verified. | `networking/agent-work/entity_savedata_stage4_audit.md` |
| `Entity.setIsAutoRemove`, `setIsAutoRemoveStranded`, `setIsDeletable` | **Unresolved:** these names were absent from traced native entity tables; scripts may define them. The local no-ops are not proven retail behavior. | `networking/agent-work/entity_savedata_stage4_audit.md` |

## Fresh PS3 Ghidra trace (2026-12-14)

The shared `SoundShapes/EBOOT.elf` project was opened read-only. Raw wrapper,
PPC instructions and helper traces are saved in the ignored
`networking/agent-work/ghidra-stub-audit.trace.log` and
`ghidra-stub-helpers.trace.log`. These findings cover native behavior; runtime
edge cases remain untested.

| Functions | Finding |
| --- | --- |
| `GameMonkeyScript.setScriptCheckpoint`, `restoreScriptCheckpoint`, `GameSystem.flushProcesses`, `Input.suppressSharing` | **Match:** retail wrappers immediately return. |
| `Video.clearColourBuffer`, `clearDepthBuffer`, `clearStencilBuffer`, `resetViewport` | **Match:** retail wrappers immediately return. |
| `Video.artTestUnloadTexturesFromFile`, `SEQUENCER_OnNoteCollect` | **Valid-call state effect matches:** retail wrappers invoke helpers that immediately return; argument and ownership behavior may differ. |
| `GameMonkeyScript.setIsCheckingInfiniteLoop` | **Mismatch:** retail stores a global flag. OpenEgg now stores the same raw argument truth value; no native reader was found in the direct reference scan, and observable effects remain unverified. |
| `GameSystem.resetSimulationTimer` | **Mismatch:** retail clears two fields, resets two wall clocks, and zeroes the countdown at offset `+0x48` of every sequencer. OpenEgg now resets the sequencer countdowns; private timing and wall-clock behavior remain open. |
| `Video.unloadAllTextures` | **Mismatch:** retail helper resets two texture-manager arrays and their associated flags; OpenEgg does nothing. Trace resource lifetimes and subsequent processing before changing it. |
| `Input.isControllerPresent` | **Intentional desktop difference:** retail checks device state; OpenEgg reports true so keyboard play does not trigger the disconnect pause. |
| Other `Input` candidates | **Unverified:** retail wrappers call platform virtual methods; the wrapper trace alone does not establish the PS3 implementation. |

## Implementation and verification (2026-12-14)

`GameSystem.resetSimulationTimer` now clears the countdown of each live
sequencer, following `0x18ba90 -> 0x16d980`. The latter iterates the same
manager list as the sequencer pause routine and writes zero to each object's
`+0x48`. A headless local check covers playing and stopped sequencers, their
step and playback state. The saved retail sequencer suite still matches
204/204 readings and all 50 local assertions pass. An identical headless PS3/OpenEgg probe now matches all 8/8 readings for
playing and stopped sequencers, preserved step, and playback state. The saved
baseline is reproducible with `python3 tests/sequencer/compare_reset_timer.py`.
A second trigger and repeated-reset probe matches **10/10** additional retail readings; run `python3 tests/sequencer/compare_reset_timer.py reset_timer_triggers`. Other timer resets remain unimplemented.

`GameMonkeyScript.setIsCheckingInfiniteLoop` now stores the raw payload's
truth value. A direct reference scan of `DAT_00423d38` found its wrapper
write but no readers. This does not verify indirect references, loop detection,
or malformed arguments. A further scan of all currently disassembled PS3
instructions found only the same write using the flag's low address operand;
indirect address calculations and undisassembled code remain possible. The
retail level scripts disable the flag during loading and enable it afterward.
Raw traces are saved under ignored `networking/agent-work/`.

A headless PS3/OpenEgg audio-memory probe captured five readings: the sample
loaded successfully and both engines returned default base note 48. Retail
reported nonzero pool totals before loading, after loading and after unloading;
OpenEgg returned zero for all three. The captured values are runtime snapshots,
not stable expected constants. The retail free-list traversal is traced, but
allocation and release ownership are not sufficiently understood to reproduce
its changing total. Probe and baseline are in ignored `tests/audio/`.

A follow-up PS3 trace located the indirect pool allocator calls that the earlier
head-pointer reference scan missed. Retail uses an aligned first-fit free list
with adjacent-block coalescing. The sound loading path also triggers middleware
allocation callbacks, whose complete allocation stream is not yet known. Two independent runs of the load/unload snapshot matched each other; OpenEgg
still matches **5/8** observations. Reversed two-sound probes show a shared
first-use allocation plus separate per-sound allocations; three pool readings
remain mismatched. See ignored `networking/agent-work/audio-pool-lifecycle-trace.md`.

The offset-based pool prototype now replays three retail free-memory snapshots
and **12/12** load/unload totals across six WAV inputs. This validates pool
bookkeeping for those logged events, not the missing OpenEgg middleware event
stream or pointer-level behavior; the script API remains at **5/8**.

The texture-manager helper resizes or resets arrays and flags; its later
consumers remain untraced. It should not be replaced with an unconditional
release of live texture resources.

## Trivial handler candidates

The following registered names resolve in the same source file to a handler that only checks argument count, returns `GM_OK`, and optionally pushes a literal. They include correct constants, deliberate stubs, desktop limitations and real missing functionality. `dynamic` means the table owner could not be resolved statically. Table names are registration labels, not necessarily retail type names. Some entries are aliases or duplicate registrations. Lines point to handlers, not registrations. Complex conditional placeholders and unregistered functions are not detected.

This scan found **143 registration candidates**; this is not a count of missing retail functions.

### animation_bindings.cpp

| Registered name | Handler | Source line | Trace status |
| --- | --- | ---: | --- |
| `AnimationModule.unloadAnimation` | `gmf_animationModuleUnload` | 939 | MATCH (scope above) |
| `anim.finishLoad` | `gmf_anim_finishLoad` | 463 | UNVERIFIED |

### audio_bindings.cpp

| Registered name | Handler | Source line | Trace status |
| --- | --- | ---: | --- |
| `Audio.getDefaultBaseNote` | `gmf_getDefaultBaseNote` | 2545 | UNVERIFIED |
| `Audio.getFreeMemory` | `gmf_getFreeMemory` | — | PARTIAL (experimental pool model) |
| `Audio.getRetriggerTime` | `gmf_zeroInt` | 2543 | UNVERIFIED |
| `Audio.isRecording` | `gmf_falseBool` | 2176 | MATCH (scope above) |
| `Audio.isRetriggering` | `gmf_falseBool` | 2176 | UNVERIFIED |
| `Audio.setRetriggerTime` | `gmf_noop` | 2175 | MATCH (scope above) |
| `Audio.startRecording` | `gmf_noop` | 2175 | MATCH (scope above) |
| `Audio.startRetriggering` | `gmf_noop` | 2175 | MATCH (scope above) |
| `Audio.stopRecording` | `gmf_noop` | 2175 | MATCH (scope above) |
| `Audio.stopRetriggering` | `gmf_noop` | 2175 | MATCH (scope above) |
| `Audio.unloadAllSounds` | `gmf_unloadAllSounds` | 1079 | MATCH (scope above) |

### entity_bindings.cpp

| Registered name | Handler | Source line | Trace status |
| --- | --- | ---: | --- |
| `dynamic.clearTelescopes` | `gmf_entity_clearTelescopes` | 1933 | UNVERIFIED |
| `dynamic.deleteAllParticles` | `gmf_EM_noop` | 71 | UNVERIFIED |
| `dynamic.getAllParticles` | `gmf_entity_getAllParticles` | 2618 | UNVERIFIED |
| `dynamic.getNumParticles` | `gmf_entity_getNumParticles` | 2622 | UNVERIFIED |
| `dynamic.hangTimeUpdate` | `gmf_entity_noop` | 1302 | UNVERIFIED |
| `dynamic.isGetting` | `gmf_entity_isGetting` | 2144 | UNVERIFIED |
| `dynamic.isPlayerRelated` | `gmf_entity_isPlayerRelated` | 2529 | UNVERIFIED |
| `dynamic.redrawSauceBase` | `gmf_entity_redrawSauceBase` | 1982 | UNVERIFIED |
| `dynamic.setIsAutoRemove` | `gmf_entity_noop` | 1302 | UNVERIFIED |
| `dynamic.setIsAutoRemoveStranded` | `gmf_entity_noop` | 1302 | UNVERIFIED |
| `dynamic.setIsDeletable` | `gmf_entity_noop` | 1302 | UNVERIFIED |
| `dynamic.update` | `gmf_entity_noop` | 1302 | UNVERIFIED |
| `particleManager.deleteAllParticles` | `gmf_EM_noop` | 71 | LIMITED |
| `particleManager.flush` | `gmf_EM_noop` | 71 | LIMITED |
| `particleManager.getNumParticles` | `gmf_EM_zeroInt` | 68 | LIMITED |
| `telescope.loadState` | `gmf_telescope_loadState` | 528 | UNVERIFIED |
| `telescope.saveState` | `gmf_telescope_saveState` | 527 | UNVERIFIED |

### gamemonkeyscript_bindings.cpp

| Registered name | Handler | Source line | Trace status |
| --- | --- | ---: | --- |
| `GameMonkeyScript.restoreScriptCheckpoint` | `gmf_GameMonkeyScript_scriptCheckpointNoop` | 543 | MATCH (scope above) |
| `GameMonkeyScript.setIsCheckingInfiniteLoop` | `gmf_GameMonkeyScript_setIsCheckingInfiniteLoop` | 521 | PARTIAL |
| `GameMonkeyScript.setScriptCheckpoint` | `gmf_GameMonkeyScript_scriptCheckpointNoop` | 543 | MATCH (scope above) |

### gamesystem_bindings.cpp

| Registered name | Handler | Source line | Trace status |
| --- | --- | ---: | --- |
| `GameSystem.flushProcesses` | `gmf_flushProcesses` | 253 | MATCH (scope above) |
| `GameSystem.openConsole` | `gmf_openConsole` | 459 | UNVERIFIED |
| `GameSystem.resetSimulationTimer` | `gmf_resetSimulationTimer` | 464 | PARTIAL |
| `GameSystem.tracTick` | `gmf_GameSystem_traceTick` | 662 | UNVERIFIED |
| `GameSystem.traceTick` | `gmf_GameSystem_traceTick` | 662 | UNVERIFIED |
| `dynamic.execute` | `OfflineLoginErrorNoOp` | 271 | UNVERIFIED |
| `dynamic.getState` | `OfflineCommunityProcessMinusOne` | 54 | UNVERIFIED |
| `dynamic.isInited` | `OfflineCommunityProcessIsInited` | 40 | UNVERIFIED |

### input_bindings.cpp

| Registered name | Handler | Source line | Trace status |
| --- | --- | ---: | --- |
| `Input.disableBackPanel` | `gmf_noop` | 78 | UNVERIFIED |
| `Input.disableShaking` | `gmf_noop` | 78 | UNVERIFIED |
| `Input.enableBackPanel` | `gmf_noop` | 78 | UNVERIFIED |
| `Input.enableShaking` | `gmf_noop` | 78 | UNVERIFIED |
| `Input.getBackTouchCount` | `gmf_zeroInt` | 76 | UNVERIFIED |
| `Input.getFrontTouchCount` | `gmf_zeroInt` | 76 | UNVERIFIED |
| `Input.getIMEResults` | `gmf_zeroInt` | 76 | MATCH (scope above) |
| `Input.getIsShaking` | `gmf_trueBool` | 74 | UNVERIFIED |
| `Input.getIsTouchHold` | `gmf_falseBool` | 72 | UNVERIFIED |
| `Input.getIsTouchMoving` | `gmf_falseBool` | 72 | UNVERIFIED |
| `Input.getPadSpeakerVolume` | `gmf_getPadSpeakerVolume` | 181 | UNVERIFIED |
| `Input.getTouchDuration` | `gmf_zeroInt` | 76 | UNVERIFIED |
| `Input.getTouchForce` | `gmf_zeroInt` | 76 | UNVERIFIED |
| `Input.getWasTouchTap` | `gmf_falseBool` | 72 | UNVERIFIED |
| `Input.isControllerPresent` | `gmf_isControllerPresent` | 400 | DESKTOP DIFFERENCE |
| `Input.suppressSharing` | `gmf_noop` | 78 | MATCH (scope above) |

### online_coordinator_bindings.cpp

| Registered name | Handler | Source line | Trace status |
| --- | --- | ---: | --- |
| `Global.NetNetwork_StoreIsCheckoutRunning` | `gmf_NetworkStoreUnavailable` | 66 | UNVERIFIED |
| `Global.Network_GetIsTrophyQueueFull` | `gmf_Network_GetIsTrophyQueueFull` | 172 | UNVERIFIED |
| `Global.Network_GetServiceSnsState` | `gmf_NetworkUnavailable` | 158 | UNVERIFIED |
| `Global.Network_IsDLCCheckComplete` | `gmf_Network_IsDLCCheckComplete` | 298 | UNVERIFIED |
| `Global.Network_LiveAreaReplaceFrame` | `gmf_Network_LiveAreaReplaceFrame` | 228 | UNVERIFIED |
| `Global.Network_NearDeleteGift` | `gmf_Network_NearDeleteGift` | 199 | UNVERIFIED |
| `Global.Network_NearLaunchApp` | `gmf_NetworkNoOp` | 162 | UNVERIFIED |
| `Global.Network_PostLevelPublishedToFb` | `gmf_NetworkNoOp` | 162 | UNVERIFIED |
| `Global.Network_RunDLCCheck` | `gmf_Network_RunDLCCheck` | 294 | UNVERIFIED |
| `Global.Network_StoreBeginInstallContent` | `gmf_NetworkStoreNoOp` | 80 | UNVERIFIED |
| `Global.Network_StoreEndInstallContent` | `gmf_NetworkStoreNoOp` | 80 | UNVERIFIED |
| `Global.Network_StoreGetHasContentToInstall` | `gmf_NetworkStoreUnavailable` | 66 | UNVERIFIED |
| `Global.Network_StoreGetIsDownloadFinished` | `gmf_NetworkStoreDownloadFinished` | 76 | UNVERIFIED |
| `Global.Network_StoreGetNumProducts` | `gmf_NetworkStoreGetNumProducts` | 127 | UNVERIFIED |
| `Global.Network_StoreIsAvailable` | `gmf_NetworkStoreIsAvailable` | 72 | UNVERIFIED |
| `Global.Network_StoreSetIconPosition` | `gmf_NetworkStoreSetIconPosition` | 122 | UNVERIFIED |
| `Global.Network_TrophySetup` | `gmf_Network_TrophySetup` | 171 | UNVERIFIED |
| `Global.Network_WebBrowserFinish` | `gmf_Network_WebBrowserFinish` | 194 | UNVERIFIED |
| `Global.Network_WebBrowserIsAvailable` | `gmf_NetworkUnavailable` | 158 | UNVERIFIED |
| `Global.Network_WebBrowserIsRunning` | `gmf_NetworkUnavailable` | 158 | UNVERIFIED |
| `Global.OnlineCoordinator_IsLoggedIntoPlatform` | `gmf_IsLoggedIntoPlatform` | 26 | UNVERIFIED |
| `Global.OnlineCoordinator_IsReadyGoOffline` | `gmf_IsReadyGoOffline` | 25 | UNVERIFIED |
| `Global.OpenEgg_Network_IsPSNSignedIn` | `gmf_OpenEggPsnSignedIn` | 50 | UNVERIFIED |

### physics_body_bindings.cpp

| Registered name | Handler | Source line | Trace status |
| --- | --- | ---: | --- |
| `physicsBody.dummy` | `gmf_pb_dummy` | 2025 | UNVERIFIED |
| `physicsBody.getShape` | `gmf_pb_getShape` | 1443 | RETAIL NO-OP: descriptor `0x415450` points to `0x8dcc4`, which returns without a value. |
| `physicsBody.putToSleep` | `gmf_pb_putToSleep` | 1193 | BODY METHOD ABSENT IN RETAIL: the multibody data type has the working sleep method. |
| `physicsShape.dummy` | `gmf_shape_dummy` | 540 | MATCH (scope above) |

### process_handle_bindings.cpp

| Registered name | Handler | Source line | Trace status |
| --- | --- | ---: | --- |
| `shader.test` | `gmf_shader_test` | 54 | UNVERIFIED |

### savedata_bindings.cpp

| Registered name | Handler | Source line | Trace status |
| --- | --- | ---: | --- |
| `Global.SAVEDATA_abortLoad` | `gmf_SAVEDATA_abortLoad` | 270 | MISMATCH |
| `Global.SAVEDATA_showNoSpaceOnMediaDialog` | `gmf_SAVEDATA_showNoSpaceOnMediaDialog` | 478 | MISMATCH |
| `Global.SAVEDATA_showOsMsgDialog` | `gmf_SAVEDATA_showOsMsgDialog` | 483 | MATCH (scope above) |

### script_compat_bindings.cpp

| Registered name | Handler | Source line | Trace status |
| --- | --- | ---: | --- |
| `GameBoard.setMaxPos` | `gmf_GameBoard_setBoundsNoop` | 526 | UNVERIFIED |
| `GameBoard.setMinPos` | `gmf_GameBoard_setBoundsNoop` | 526 | UNVERIFIED |
| `Global.beginTexture` | `gmf_beginTexture` | 564 | UNVERIFIED |
| `Global.deleteLoadedTextures` | `gmf_deleteLoadedTextures` | 580 | UNVERIFIED |
| `Global.drawTexture` | `gmf_drawTexture` | 585 | UNVERIFIED |
| `Global.endTexture` | `gmf_endTexture` | 569 | UNVERIFIED |
| `Global.isUsesTexture` | `gmf_isUsesTexture` | 558 | UNVERIFIED |
| `Global.loadTexture` | `gmf_loadTexture` | 574 | UNVERIFIED |
| `Global.setIsUsesTexture` | `gmf_setIsUsesTexture` | 552 | UNVERIFIED |
| `Global.setTexture` | `gmf_setTexture` | 546 | UNVERIFIED |

### sequencer_bindings.cpp

| Registered name | Handler | Source line | Trace status |
| --- | --- | ---: | --- |
| `Global.SEQUENCER_OnNoteCollect` | `gmf_SEQUENCER_OnNoteCollect` | 815 | MATCH (scope above) |
| `Global.SEQUENCER_SetMasterPulse` | `gmf_SEQUENCER_SetMasterPulse` | 819 | MATCH (scope above) |

### shape_bindings.cpp

| Registered name | Handler | Source line | Trace status |
| --- | --- | ---: | --- |
| `shape.isUsesTexture` | `gmf_VMSHAPE_isUsesTexture` | 746 | UNVERIFIED |
| `shape.setIsUsesTexture` | `gmf_VMSHAPE_setIsUsesTexture` | 741 | UNVERIFIED |
| `shape.setTexture` | `gmf_VMSHAPE_setTexture` | 736 | UNVERIFIED |

### stringhelper_bindings.cpp

| Registered name | Handler | Source line | Trace status |
| --- | --- | ---: | --- |
| `Global.STRINGSTREAM_Delete` | `gmf_STRINGSTREAM_Delete` | 572 | UNVERIFIED |

### system_bindings.cpp

| Registered name | Handler | Source line | Trace status |
| --- | --- | ---: | --- |
| `Global.BreakPoint` | `gmf_BreakPoint` | 424 | UNVERIFIED |
| `Global.DumpSounds` | `gmf_DumpSounds` | 453 | UNVERIFIED |
| `Global.DumpTextures` | `gmf_DumpTextures` | 452 | UNVERIFIED |
| `Global.Localization_IsSCEE` | `gmf_Localization_IsSCEE` | 656 | UNVERIFIED |
| `Global.Memory_StatsPrintAll` | `gmf_Memory_StatsPrintAll` | 487 | UNVERIFIED |
| `Global.Memory_StatsPrintDelta` | `gmf_Memory_StatsPrintDelta` | 488 | UNVERIFIED |
| `Global.PROFILER_WidgetCmd` | `gmf_PROFILER_WidgetCmd` | 484 | UNVERIFIED |
| `Global.PROFILE_MARKER_POP` | `gmf_PROFILE_MARKER_POP` | 486 | UNVERIFIED |
| `Global.PROFILE_MARKER_PUSH_PROCESS` | `gmf_PROFILE_MARKER_PUSH_PROCESS` | 485 | UNVERIFIED |
| `Global.PrintTableStats` | `gmf_PrintTableStats` | 451 | UNVERIFIED |
| `Global.SYSTEM_IsBeta` | `gmf_SYSTEM_IsBeta` | 576 | UNVERIFIED |
| `Global.SetDebuggingSomething` | `gmf_SetDebuggingSomething` | 449 | UNVERIFIED |
| `Global.SetIsOccludingUpdates` | `gmf_SetIsOccludingUpdates` | 400 | UNVERIFIED |
| `Global.TraceCallStack` | `gmf_TraceCallStack` | 450 | UNVERIFIED |
| `Global.assert` | `gmf_assert` | 429 | UNVERIFIED |
| `Global.myprint` | `gmf_myprint` | 433 | UNVERIFIED |

### vector2d_bindings.cpp

| Registered name | Handler | Source line | Trace status |
| --- | --- | ---: | --- |
| `vector2D.isvector2D` | `gmf_isvector2DMember` | 147 | UNVERIFIED |

### video_bindings.cpp

| Registered name | Handler | Source line | Trace status |
| --- | --- | ---: | --- |
| `Video.appendToPostProcessDList` | `gmf_appendToPostProcessDList` | 479 | MATCH (scope above) |
| `Video.artTestUnloadTexturesFromFile` | `gmf_artTestUnloadTexturesFromFile` | 480 | MATCH (scope above) |
| `Video.beginRenderBufferTexture` | `gmf_beginRenderBufferTexture` | 280 | MATCH (scope above) |
| `Video.clearColourBuffer` | `gmf_clearColourBuffer` | 249 | MATCH (scope above) |
| `Video.clearDepthBuffer` | `gmf_clearDepthBuffer` | 247 | MATCH (scope above) |
| `Video.clearStencilBuffer` | `gmf_clearStencilBuffer` | 252 | MATCH (scope above) |
| `Video.createRenderBufferTexture` | `gmf_createRenderBufferTexture` | 261 | MATCH (scope above) |
| `Video.deactivateShaders` | `gmf_deactivateShaders` | 266 | MATCH (scope above) |
| `Video.destroyAllRenderBufferTextures` | `gmf_destroyAllRenderBufferTextures` | 251 | MATCH (scope above) |
| `Video.destroyAllShaders` | `gmf_destroyAllShaders` | 270 | UNVERIFIED |
| `Video.destroyRenderBufferTexture` | `gmf_destroyRenderBufferTexture` | 275 | MATCH (scope above) |
| `Video.disableScissorBox` | `gmf_disableScissorBox` | 339 | MATCH (scope above) |
| `Video.enableScissorBox` | `gmf_enableScissorBox` | 338 | MATCH (scope above) |
| `Video.endRenderBufferTexture` | `gmf_endRenderBufferTexture` | 281 | MATCH (scope above) |
| `Video.getPostProcessTexture` | `gmf_getPostProcessTexture` | 260 | MATCH (scope above) |
| `Video.getRenderBufferMode` | `gmf_getRenderBufferMode` | 262 | MATCH (scope above) |
| `Video.getRenderBufferModeTextureID` | `gmf_getRenderBufferModeTextureID` | 263 | MATCH (scope above) |
| `Video.resetViewport` | `gmf_resetViewport` | 250 | MATCH (scope above) |
| `Video.setScissorBox` | `gmf_setScissorBox` | 337 | MATCH (scope above) |
| `Video.unloadAllTextures` | `gmf_unloadAllTextures` | 652 | MISMATCH |
| `Video.useRenderBufferInShader` | `gmf_useRenderBufferInShader` | 264 | MATCH (scope above) |
| `dynamic.notifyEvent` | `gmf_defaultNotifyEvent` | 985 | UNVERIFIED |

## Coverage limits

- The scan recognises straightforward registration syntax and handlers defined in the same file. It misses dynamically generated names, cross-file handlers, partially implemented routines, fixed-return branches with parameter handling, and helpers with no visible effects.
- The retail symbol list is an address index, not a definitive list of every PS3 API or proof of receiver ownership.
- Previous retail probes and static traces should be reviewed per function. Do not interpret this inventory as a parity percentage.
