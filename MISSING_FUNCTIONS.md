# Missing and partial engine work

This is a work list, not a parity score. Entries marked **unverified** need
retail traces or tests before assuming they are missing. See the linked reports
for results, test limitations and reproduction details.

## Known missing or partial behavior

- [ ] `SAVEDATA_abortLoad` — active requests can be cancelled; compare cancellation side effects. Immediate-abort status varies on retail with worker timing.
- [ ] `SAVEDATA_showNoSpaceOnMediaDialog` — desktop popup and traced one-shot guard are connected; native worker timing remains unverified.
- [ ] `Video.unloadAllTextures` — registry reset and held-handle cases match a retail probe; verify other manager and resource-lifetime paths.
- [ ] `GameSystem.resetSimulationTimer` — frame-clock and sequencer resets are implemented; verify the second retail clock and private fields.
- [ ] `Audio.getFreeMemory` — account for the remaining retail pool allocations and their timing.
- [ ] `Entity.freeze` and `EntityManager.createEntity` — investigate remaining manager interactions and the retail nonzero-physics allocation edge case; normal cases are implemented.
- [ ] `Input.setLightBar` — connect controller hardware support; currently logs the request.
- [ ] `VideoHelper.VIDEOHELPER_DrawLine`, `VIDEOHELPER_DrawPolygon`, `VIDEOHELPER_DrawThickRect`, `VIDEOHELPER_DrawThickRectCentered` — resolve the reported rendering differences.
- [ ] DrawList `setTextureSubImg`, textured shapes and palette updates — resolve the reported pixel mismatches.
- [ ] DrawList text rendering and icon alignment — resolve the reported font, shadow and layout mismatches.
- [ ] DrawList static-surface depth and stencil — complete shared depth and sample behavior.
- [ ] Physics rotation and `getDir` — trace the remaining small direction drift.
- [ ] Chain-swing physics — investigate the remaining motion drift and force cases.

Details: [stub audit](reports/STUB_AUDIT.md), [entity bindings](reports/ENTITY_BASE_BINDINGS.md), [DrawList](reports/DRAWLIST.md), [physics](reports/PHYSICS.md), [chain swing](reports/CHAIN_SWING.md), and [audio](reports/AUDIO.md).

## Implemented with known limitations

- [ ] `Logger.getOutput` and `Logger.getChangeID` — connect missing engine log producers and initial change count.
- [ ] `Logger.outputToFile` — invalid and missing-argument behavior differs from retail; retail can crash.
- [ ] `GameSystem.isShouldPauseOnTaskSwitch` and `setShouldPauseOnTaskSwitch` — verify the flag's effect on task switching; no-argument setter behavior differs.
- [ ] `GameMonkeyScript.saveTableToJsonFile` and `saveTableToCompressedJsonFile` — unsupported object values differ; ordinary JSON round trips match tested cases.
- [ ] `GameMonkeyScript.setIsCheckingInfiniteLoop` — trace consumers of the stored flag.
- [ ] Input text entry, controller selection, touch and speaker features — verify platform behavior and finish applicable desktop backends.
- [ ] `Input.setMousePos` — desktop cursor movement works; the active PS3 device implementation is unverified.
- [ ] Audio voice, effects and playback paths — continue waveform and lifecycle comparisons.
- [ ] Rendering capture and synchronization — verify failed and unverified cases before drawing parity conclusions.

Details: [GameMonkeyScript](reports/GAMEMONKEYSCRIPT.md), [input](reports/INPUT_BINDINGS.md), [graphics](reports/GRAPHICS.md), and [audio speed](reports/AUDIO_SPEED_WAVEFORM.md).

## Candidates to trace

- [ ] Audit the remaining constant-return and empty handlers; some are correct retail no-ops. The latest scan found 148 candidates, not 148 confirmed omissions.
- [ ] Verify the retail ownership and behavior of entity auto-removal, deletability, particle-manager, telescope and physics-body candidate handlers.
- [ ] Check platform, store, trophy and online placeholders against the PS3 trace and the intended desktop behavior.
- [ ] Review unmatched retail wrapper names and dynamically registered methods; do not treat a name-only mismatch as proof of a missing binding.
- [ ] Expand coverage for shader parameters, animation lifecycle, entity culling, player rendering, contacts and sequencer edge cases.

See [STUB_AUDIT.md](reports/STUB_AUDIT.md), [DRAWLIST_INVENTORY.md](reports/DRAWLIST_INVENTORY.md), and [TODO.md](TODO.md) for the detailed inventories and broader engine work.
