# Audio waveform report

Retail source: installed PS3 game in RPCS3.
Retail WAV files stay under ignored `tests/_results/audio/waveforms/`.

Alignment allows up to 30 ms; RMS ratio is OpenEgg divided by retail.

| Case | Shift ms | Correlation | RMS ratio | Left RMS ratio | Right RMS ratio | Result |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| normal | 0.0 | 1.000 | 1.000 | 1.000 | 1.000 | PASS |
| lowpass_400 | 0.0 | 1.000 | 1.000 | 1.000 | 1.000 | PASS |
| lowpass_bypassed | 0.0 | 1.000 | 1.000 | 1.000 | 1.000 | PASS |
| lowpass_4000 | 0.0 | 1.000 | 1.000 | 1.000 | 1.000 | PASS |

Deterministic score: **4/4**; variable cases excluded: **0**; deterministic failures: **0/4**.

Thresholds: correlation ≥0.99, RMS within 2%, alignment within 30 ms. Variable cases are shown for reference but do not affect the score. This checks a few short sounds, not full audio parity.
