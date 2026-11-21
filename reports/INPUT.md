# Input repeat

Retail PS3 uses a repeat state machine for `onKeyType`. Its defaults are a
200 ms initial delay and a 38 ms repeat interval. `Input.getTypeDelay`,
`Input.getTypeRate` and their setters matched retail in four script readings.

A headless RPCS3 test held Right: type events occurred at relative ticks
0, 12, 15, 18, 21, 24, 27 and 30. OpenEgg produced the same tick sequence.
A second test pressed Left while holding Right, then released Left: both
engines repeated Right first, emitted Left on its press, and did not resume
Right after Left was released. The PS3 input handler was traced at 0x396b4;
its constructor at 0x3927c supplies the default thresholds.

These tests cover keyboard input and the tested two-key sequence. Controller
axes, input suppression, unusual rate values and other combinations still
need retail comparisons.
