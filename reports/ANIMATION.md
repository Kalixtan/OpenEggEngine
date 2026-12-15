# Animation probe

The PS3 registration trace stores `BASE_MS_PER_STEP` as 62.5 ms. OpenEgg
previously used 125 ms, so scripts using this constant could set animation
durations twice as long. In a headless editor `SlimeEyes` probe, its body and
face now both report the retail duration of 500 ms and frame 2 after setting
frame 1 (previously 1000 ms and frame 1). Full animation and visual parity
remain unverified. Ten requested frame indices now produce the same body and
face frame readings as retail; reported play positions are within 0.0001 ms.
Run `python3 tests/animation/compare_slime_frames.py` with the private editor
fixture and retail capture present.
An additional 21 playback-position samples from 0 to 500 ms select the same
body and face frames, with reported positions within 0.0001 ms; run
`python3 tests/animation/compare_slime_positions.py`. These are seek checks,
not a visual comparison of live playback.

For the same creature, a live frame-4 probe found that retail still renders
indexed animations when draw-list alpha is zero. OpenEgg previously inherited
that alpha, making the creature faded or invisible. Indexed animation draws
now use opaque draw colour, preserving their palette alpha. With alpha 0 and
1, both retail and OpenEgg show the sampled body and face colours; the two
local sampled regions are identical. Captures have differing background and
edge pixels, so this is not a full-frame parity score. Run
`python3 tests/animation/compare_slime_alpha.py` with the private fixture and
retail captures present.

Generated: 2026-12-12 23:23 UTC
Retail comparison: **39/39 matched**.
Asset: `Platformer/gameAssets/checkpointTriggeredInactive.fsa` (copied from the supplied extracted game data for this run).
Local checks: **16/16 passed**.

## Update and draw timing

A paired fixed-step probe starts, pauses, restarts and seeks two attached
animations during process update and postUpdate, including a pause toggle.
All 16 update/post observations match retail. Three render callbacks were
observed on both engines; their animation positions now match after moving
the animation update after postUpdate. Five retail draw callbacks were skipped
when multiple simulation ticks ran per render, so those frames are unverified.

## Checks

| Check | Result |
| --- | --- |
| resource loaded | PASS |
| frame count exposed | PASS |
| dimensions positive | PASS |
| play time round trip | PASS |
| seek round trip | PASS |
| frame selection boundaries | PASS |
| play/pause states | PASS |
| reverse state | PASS |
| unload leaves shared cache intact | PASS |
| custom sequence frame selection | PASS |
| shared resource sequence state | PASS |
| cache clear preserves live handles | PASS |
| missing resource stays empty | PASS |
| retail fault warning is precise | PASS |
| entity missing resource warns | PASS |
| module load remains detached; speed has no effect | PASS |

## Readings

| Probe | OpenEgg | Retail | Match |
| --- | --- | --- | --- |
| `Animation.getNumImages.initial` | `35` | `35` | yes |
| `Animation.getNumFrames.initial` | `35` | `35` | yes |
| `Animation.getSourcePixelWidth.initial` | `60.000000` | `60.000000` | yes |
| `Animation.getSourcePixelHeight.initial` | `80.000000` | `80.000000` | yes |
| `Animation.getCurrentFrame.initial` | `0` | `0` | yes |
| `Animation.getPlayTime.initial` | `1000.000000` | `1000.000000` | yes |
| `Animation.isPlaying.initial` | `0` | `0` | yes |
| `Animation.isPaused.initial` | `1` | `1` | yes |
| `Animation.isDone.initial` | `0` | `0` | yes |
| `Animation.getNumImages.sharedResource` | `35` | `35` | yes |
| `Animation.getPlayTime.changed` | `120.000000` | `120.000008` | yes |
| `Animation.getPlayPosition.seek` | `60.000004` | `60.000004` | yes |
| `Animation.getCurrentFrame.seek` | `17` | `17` | yes |
| `Animation.getCurrentFrame.firstFrame` | `0` | `0` | yes |
| `Animation.getCurrentFrame.set` | `8` | `8` | yes |
| `Animation.getCurrentFrame.clampedFrame` | `34` | `34` | yes |
| `Animation.isPlaying.play` | `1` | `1` | yes |
| `Animation.isPaused.play` | `0` | `0` | yes |
| `Animation.isPlaying.pause` | `0` | `0` | yes |
| `Animation.isPaused.pause` | `1` | `1` | yes |
| `Animation.isPlaying.playOnce` | `1` | `1` | yes |
| `Animation.isDone.end` | `1` | `1` | yes |
| `Animation.isPlaying.end` | `0` | `0` | yes |
| `Animation.isReversed.true` | `1` | `1` | yes |
| `Animation.getCurrentFrame.reversed` | `34` | `34` | yes |
| `Animation.isReversed.false` | `0` | `0` | yes |
| `Animation.getNumFrames.customSequence` | `2` | `2` | yes |
| `Animation.getNumFrames.sharedSequence` | `2` | `2` | yes |
| `Animation.getCurrentFrame.sequenceFirst` | `0` | `0` | yes |
| `Animation.getCurrentFrame.sequenceSecond` | `34` | `34` | yes |
| `Animation.getNumImages.unloaded` | `35` | `35` | yes |
| `Animation.getNumImages.sharedStillLoaded` | `35` | `35` | yes |
| `Animation.getNumFrames.individualReload` | `2` | `2` | yes |
| `Animation.getNumImages.afterUnloadAll` | `35` | `35` | yes |
| `Animation.getNumFrames.afterUnloadAll` | `35` | `35` | yes |
| `Animation.getPlayPosition.slowSpeed` | `0.000000` | `0.000000` | yes |
| `Animation.getPlayPosition.fastSpeed` | `0.000000` | `0.000000` | yes |
| `Animation.setPlayTimeSpeed.noEffect` | `1` | `1` | yes |
| `Animation.getPlayPosition.moduleLoadDetached` | `1` | `1` | yes |
| `Animation.getNumImages.missingResource` | `0` | `retail fault at 0x48` | retail crash confirmed |
| `Entity.loadAnimation.missingResource` | `0` | `retail fault at 0x48` | retail crash confirmed |

The PS3 `COLOURSCHEME_SetAnimationPaletteColour` binding (`0x1d317c`)
resolves the two scheme colours and calls `0xb6b08`. That helper updates the
selected animation palette bank using the same generator (`0x47498`) as the
texture palette path. OpenEgg now uses that shared generator and converts its
ABGR storage to RGBA for animation uploads. A packed-channel check and an
OpenEgg SwayingTree frame using scheme 100 pass; the sampled fill and outline
match the retail scene's colours. A separate retail animation capture showed
those colours but omitted its control marker and was rejected: exact animation
pixel parity and capture synchronization remain unverified.

A follow-up uses one paused SwayingTree animation at frame 0 with scheme 100,
an independent red marker, disabled culling, and a larger draw list. Retail's
second and third captures match and contain both the tree and marker; OpenEgg
renders the same sampled fill and outline. The unmasked 1920×1080 comparison
matches 99.902103% of pixels (2,030 differ). The marker does not prove native
animation submission timing, so this remains unverified for full pixel parity.
Earlier two-draw captures omitted the second animation and are not scored.
