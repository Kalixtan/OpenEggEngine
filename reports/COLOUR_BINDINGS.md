# Colour bindings

`COLOUR_MakeInterpolatedColour(amount, first, second)` creates a new colour
using the retail HSL interpolation routine. The amount is clamped: zero selects
the second colour and one selects the first. Eight cases (24 RGB readings)
match the PS3 engine, including hue wrapping, mixed colours and grey. Invalid
arguments and unusual floating-point values have not been verified.

The colour manager transition methods and remaining colour scheme functions
are still missing. Their retail wrappers have been traced, but their shared
transition and palette state need further investigation.
