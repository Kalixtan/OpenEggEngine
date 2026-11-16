# Audio waveform report

Retail source: installed PS3 game in RPCS3.
Retail WAV files stay under ignored `tests/_results/audio/waveforms/`.

Alignment allows up to 30 ms; RMS ratio is OpenEgg divided by retail.

| Case | Shift ms | Correlation | RMS ratio | Left RMS ratio | Right RMS ratio | Result |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| no_loop | 0.0 | 1.000 | 1.000 | 1.000 | 1.000 | PASS |
| loop_count_1 | 0.0 | 1.000 | 1.000 | 1.000 | 1.000 | PASS |
| loop_count_2 | 0.0 | 1.000 | 1.000 | 1.000 | 1.000 | PASS |
| loop_count_3 | 0.0 | 1.000 | 1.000 | 1.000 | 1.000 | PASS |
| loop_forever_timed_stop | 0.0 | 1.000 | 1.000 | 1.000 | 1.000 | PASS |
| offset_loop_1 | 0.0 | 1.000 | 1.000 | 1.000 | 1.000 | PASS |

Deterministic score: **6/6**; variable cases excluded: **0**; deterministic failures: **0/6**.

Thresholds: correlation ≥0.99, RMS within 2%, alignment within 30 ms. Variable cases are shown for reference but do not affect the score. This checks a few short sounds, not full audio parity.
