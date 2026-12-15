# Missing and partial engine work

This is a work list, not a parity score. Entries marked **unverified** need
retail traces or tests before assuming they are missing. See the linked reports
for results, test limitations and reproduction details.

## Known missing or partial behavior

- [x] `SAVEDATA_abortLoad` — cancellation and ticket effects checked against retail; outcomes depend on worker timing.
- [x] `SAVEDATA_showNoSpaceOnMediaDialog` — guarded desktop popup waits before returning.
- [x] `SAVEDATA_setSaveSystemSafe` — the safety flag and request state gate shutdown.
- [x] `Video.unloadAllTextures` — held handles, cache resets and missing-texture cases match sampled retail probes.
- [x] `GameSystem.resetSimulationTimer` — clock and sequencer resets match the traced and tested cases.
- [ ] `Audio.getFreeMemory` — account for the remaining retail pool allocations and their timing.
- [x] `Entity.freeze` — manager, contact, animation and body cases match sampled retail probes for valid entities.
- [ ] `EntityManager.createEntity` — investigate the retail nonzero-physics uninitialized-pointer edge case.
- [ ] `Entity.refreshFunctionCache` — OpenEgg refreshes `onMusicTrigger`; trace whether retail also caches other callbacks.
- [ ] `Process.refreshFunctionCache` — OpenEgg currently does nothing; trace the retail callback-cache effects.
- [ ] `REALPOINT.normalize`, `getNormalized`, `getRightNormal`, `getLeftNormal`, `dot`, `distance`, `scalarProjectOnto`, `vectorProjectOnto`, `getVectorToPointNormalized`, `getVectorToPoint` — implemented from the PS3 instruction paths and locally tested; retail runtime, malformed inputs and non-finite values remain unverified.
- [ ] `Input.setLightBar` — connect controller hardware support; currently logs the request.
- [ ] `VideoHelper.VIDEOHELPER_DrawLine`, `VIDEOHELPER_DrawPolygon`, `VIDEOHELPER_DrawThickRect`, `VIDEOHELPER_DrawThickRectCentered` — resolve the reported rendering differences.
- [ ] DrawList `setTextureSubImg`, textured shapes and palette updates — resolve the reported pixel mismatches.
- [ ] SauceBase decoration rendering — verify retail draw order, colours and animation beyond the tested editor examples.
- [ ] DrawList text rendering and icon alignment — resolve the reported font, shadow and layout mismatches.
- [ ] DrawList static-surface depth and stencil — complete shared depth and sample behavior.
- [ ] Physics rotation and `getDir` — trace the remaining small direction drift.
- [ ] Chain-swing physics — investigate the remaining motion drift and force cases.

Details: [stub audit](reports/STUB_AUDIT.md), [entity bindings](reports/ENTITY_BASE_BINDINGS.md), [DrawList](reports/DRAWLIST.md), [physics](reports/PHYSICS.md), [chain swing](reports/CHAIN_SWING.md), and [audio](reports/AUDIO.md).

## Implemented with known limitations

- [ ] `Logger.getOutput` and `Logger.getChangeID` — connect missing engine log producers; the initial change count is traced.
- [ ] `Logger.outputToFile` — invalid and missing-argument behavior differs from retail; retail can crash.
- [ ] `GameSystem.isShouldPauseOnTaskSwitch` and `setShouldPauseOnTaskSwitch` — verify the flag's effect on task switching; no-argument setter behavior differs.
- [ ] `GameMonkeyScript.saveTableToJsonFile` and `saveTableToCompressedJsonFile` — unsupported object values differ; ordinary JSON round trips match tested cases.
- [ ] `GameMonkeyScript.setIsCheckingInfiniteLoop` — trace consumers of the stored flag.
- [ ] `STRINGHELPER_GetLastOccurrence` — missing searches match retail; a matching retail probe hangs, while OpenEgg returns a value.
- [ ] Input text entry, controller selection, touch and speaker features — verify platform behavior and finish applicable desktop backends.
- [ ] Audio voice, effects and playback paths — continue waveform and lifecycle comparisons.
- [ ] Rendering capture and synchronization — verify failed and unverified cases before drawing parity conclusions.

Details: [GameMonkeyScript](reports/GAMEMONKEYSCRIPT.md), [input](reports/INPUT_BINDINGS.md), [graphics](reports/GRAPHICS.md), and [audio speed](reports/AUDIO_SPEED_WAVEFORM.md).

## Candidates to trace

- [ ] Audit the remaining constant-return and empty handlers; some are correct retail no-ops. The latest scan found 148 candidates, not 148 confirmed omissions.
- [x] Verify entity auto-removal and deletability method ownership and sampled null-call behavior.
- [ ] Verify the retail ownership and behavior of particle-manager, telescope and remaining physics-body candidate handlers.
- [ ] Check platform, store, trophy and online placeholders against the PS3 trace and the intended desktop behavior.
- [ ] Review unmatched retail wrapper names and dynamically registered methods; do not treat a name-only mismatch as proof of a missing binding.
- [ ] Expand coverage for shader parameters, animation lifecycle, entity culling, player rendering, contacts and sequencer edge cases.

See [STUB_AUDIT.md](reports/STUB_AUDIT.md), [DRAWLIST_INVENTORY.md](reports/DRAWLIST_INVENTORY.md), and [TODO.md](TODO.md) for the detailed inventories and broader engine work.
