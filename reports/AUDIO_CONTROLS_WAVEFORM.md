# Audio waveform report

Retail source: installed PS3 game in RPCS3.
Retail WAV files stay under ignored `tests/_results/audio/waveforms/`.

Alignment allows up to 30 ms; RMS ratio is OpenEgg divided by retail.

| Case | Shift ms | Correlation | RMS ratio | Left RMS ratio | Right RMS ratio | Result |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| speed_half | 0.0 | 1.000 | 1.000 | 1.000 | 1.000 | PASS |
| speed_double | 0.0 | 1.000 | 1.000 | 1.000 | 1.000 | PASS |
| speed_double_deferred | 0.0 | 0.872 | 1.021 | 1.021 | 1.021 | VAR / EXCLUDED |
| fade_40 | 0.0 | 0.997 | 0.995 | 0.995 | 0.995 | PASS |
| loop_one | 0.0 | 1.000 | 1.000 | 1.000 | 1.000 | PASS |
| pause_resume | 0.0 | 1.000 | 1.000 | 1.000 | 1.000 | PASS |
| pan_left | 0.0 | 1.000 | 1.000 | 1.000 | silent | PASS |
| pan_right | 0.0 | 1.000 | 1.000 | silent | 1.000 | PASS |
| gate_100_ms | 0.0 | 0.997 | 1.013 | 1.013 | 1.013 | PASS |

Variable cases:

- **speed_double_deferred:** VAR: three valid PS3 repeats handed off at different phases (no switch within the clip, sample 768, immediate); two additional captures had discontinuous source PCM and were excluded. This timing-dependent case is excluded from the deterministic score.

Deterministic score: **8/8**; variable cases excluded: **1**; deterministic failures: **0/8**.

Thresholds: correlation ≥0.99, RMS within 2%, alignment within 30 ms. Variable cases are shown for reference but do not affect the score. This checks a few short sounds, not full audio parity.
