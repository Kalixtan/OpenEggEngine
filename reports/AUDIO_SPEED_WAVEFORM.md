# Audio waveform report

Retail source: installed PS3 game in RPCS3.
Retail WAV files stay under ignored `tests/_results/audio/waveforms/`.

Alignment allows up to 30 ms; RMS ratio is OpenEgg divided by retail.

| Case | Shift ms | Correlation | RMS ratio | Left RMS ratio | Right RMS ratio | Result |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| immediate_2x | 0.0 | 1.000 | 1.000 | 1.000 | 1.000 | PASS |
| delay_1_tick | 0.0 | 1.000 | 1.000 | 1.000 | 1.000 | PASS |
| delay_2_ticks | 0.0 | 0.983 | 0.997 | 0.997 | 0.997 | FAIL |
| delay_3_ticks | 0.0 | 1.000 | 1.000 | 1.000 | 1.000 | PASS |

Deterministic score: **3/4**; variable cases excluded: **0**; deterministic failures: **1/4**.

Thresholds: correlation ≥0.99, RMS within 2%, alignment within 30 ms. Variable cases are shown for reference but do not affect the score. This checks a few short sounds, not full audio parity.
