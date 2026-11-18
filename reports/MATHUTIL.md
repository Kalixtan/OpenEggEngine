# MathUtil

The ten angle, digit, range and contour functions added in this update match
45 sampled PS3 readings. Separate probes confirm that contour positions zero
and one stop the calling script on both engines. The existing math suite also
matches 63/63 readings.

The comparisons print floats to six decimal places. Bit-exact `atan2` and
remainder behavior, unusual argument types, and extreme integer overflow cases
remain unverified. Digit operations bound the divisor loop on the host.
