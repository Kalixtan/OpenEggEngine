# Test reports

| Report | Contents |
| --- | --- |
| `SEQUENCER.md` | Sequencer output comparison and local assertions |
| `PHYSICS.md` | Physics and entity output comparison |
| `AIHELPER.md` | Focused AIHelper comparisons |
| `AUDIO.md` | Script-visible audio comparisons |
| `AUDIO_WAVEFORM.md` | Basic waveform comparisons |
| `AUDIO_CONTROLS_WAVEFORM.md` | Audio control waveform comparisons |
| `ANIMATION.md` | Animation resource and playback checks |
| `ANIMATION_EXTENDED.md` | FSA bounds, negative indices, entity clock |
| `LOCAL_ASSERTIONS.md` | Local sequencer assertion details |
| `GRAPHICS.md` | Matched-settings rendering comparisons |
| `GAME_EFFECTS.md` | Game effect flag comparisons |
| `DRAWLIST.md` | DrawList function traces and focused local checks |
| `DRAWLIST_BULK.md` | Batched retail/OpenEgg drawing comparisons |
| `DRAWLIST_INVENTORY.md` | All registered DrawList methods and known coverage |
| `STUB_AUDIT.md` | Missing API candidates and trivial handlers to trace |
| `MISSING_FUNCTIONS.md` | Retail symbol names without an exact local binding-name match |

Refresh paired reports with `python3 tests/compare_all.py`. Run waveform and
animation probes using the commands in their test READMEs. Raw logs and captured
waveforms stay under ignored `tests/_results/`.

Scores cover captured cases only; they do not measure total engine completion.
