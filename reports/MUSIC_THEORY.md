# MusicTheory

The PS3 native process stores the active scale, mode and transpose. Its four
scale records were checked in the running retail process; the calculation paths
were traced in Ghidra.

The headless retail and OpenEgg probes match for the requested getters and
mode setter. The comparison covers all four scales, positive and negative
positions, offsets and modes, an explicit scale argument, transposition, and
scale cycling. A separate player probe matches the empty player list, positive
and negative player positions, the highest of two players, and a scale change.

The tests cover these cases, not every invalid argument or extreme number.
Retail can access invalid scale indices without bounds checks; OpenEgg raises
an exception instead. Player entities without a usable physics body also need
further comparison.

On the latest rerun, all 40 general readings and five player readings matched;
both retail captures included their completion marker.
