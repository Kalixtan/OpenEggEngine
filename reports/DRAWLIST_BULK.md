# DrawList bulk pixel probe

One frame-stable scene ran on both engines at 1920×1080 with MSAA off.
Scores cover only these regions; edge masking can hide geometry errors.

These are state and drawing smoke cases, not exhaustive checks of each method.

| Case | Raw foreground | Interior foreground | Excluded foreground | Unexplained pixels | Residual over 1 LSB |
| --- | ---: | ---: | ---: | ---: | ---: |
| red | 99.350649% | 100.000000% | 608 | 0 | 0 |
| green | 99.350649% | 100.000000% | 608 | 0 | 0 |
| blue | 99.352751% | 100.000000% | 608 | 0 | 0 |
| float_colour | 99.350649% | 100.000000% | 608 | 0 | 0 |
| depth_write_off | 99.350649% | 100.000000% | 604 | 0 | 0 |
| depth_write_on | 99.350649% | 100.000000% | 604 | 0 | 0 |
| depth_test_on | 99.352751% | 100.000000% | 604 | 0 | 0 |
| attributes_restore | 99.350649% | 100.000000% | 604 | 0 | 0 |
| stencil_default | 99.350649% | 100.000000% | 604 | 0 | 0 |
| cull_zero | 99.350649% | 100.000000% | 604 | 0 | 0 |
| cull_one | 99.352751% | 100.000000% | 604 | 0 | 0 |
| cull_two | empty | N/A | 0 | 0 | 0 |
| cull_invalid | 99.350649% | 100.000000% | 604 | 0 | 0 |
| translate | 99.350649% | 100.000000% | 604 | 0 | 0 |
| rotate_zero | 99.352751% | 100.000000% | 604 | 0 | 0 |
| rotate_vector | 99.052965% | 100.000000% | 884 | 0 | 0 |

0 cases require review.
The 1-LSB column is diagnostic only; the exact model remains the check.
The empty cull-two region checks rejection; it has no foreground score.
