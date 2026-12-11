# Chain Swing

The game object is `Platformer_EntityPacks_Experimental_Chain2`. Its links
use distance joints, a revolute joint connects the first link to its body,
and a pin joint anchors that body. The script changes its length by moving,
adding and removing links, then replacing the first revolute joint.

A headless PS3/OpenEgg probe with an anchored five-body chain matches at tick
1 but diverges in motion. At tick 30 the end body is at (1.697466, -2.681619)
on retail and (1.678182, -2.833275) on OpenEgg. The anchor remained at zero
in this short synthetic test; this does not reproduce the reported anchor
failure or check player attachment and retraction.

The PS3 distance-joint setup computes its rest length from the two supplied
world anchors. OpenEgg uses Box2D's distance-joint initialization, which also
uses those anchors, but additionally clamps small lengths to linear slop. The
impact on this object and the source of the motion drift remain unverified.

The physics comparison now includes two synthetic linked-body cases:
`chain_swing.gm` uses a pin and revolute anchor, and `chain_free.gm` uses a
fixed anchor with distance joints. Both use saved retail captures. Of their
36 position and velocity readings, 20 match exactly; signed zero is treated
as equal. The probes do not yet test actual object configuration, link
insertion/removal, player attachment or retraction.

## Joint investigation

A third paired probe deletes and recreates the top revolute joint during a
swing. It captures all 25 planned readings on both engines. The anchor stays
at zero in this setup, but the end-body motion already differs before the
replacement and remains different afterwards. This does not reproduce the
reported floating anchor or test insertion/removal of a chain link.

The only change to the distance-joint source relative to the original vendored
copy initializes its reaction-force direction; the revolute solver, island
and world have larger patches. A temporary experiment adding the older
Box2D distance-position correction clamp did not change either chain probe.
Changing the velocity iterations from two to four changed the trajectory but
did not make it match retail. Both experiments were reverted. These results
cannot rule out other Box2D or binding differences.

## High-accuracy joints

Retail's setter at `0x97250` calls `0x353ac`, which sets the joint-definition
flag regardless of the supplied argument. The island solver at `0x157bd8`
uses 60 velocity and up to 81 position iterations when any joint is flagged.
OpenEgg previously stored the argument and ignored it. The flag now selects
the same iteration limits for that island; unrelated islands retain their
normal limits.

The fixed-anchor chain now matches all 12 sampled motion values. For the
pin-anchored chain, the tick-30 vertical difference fell from 0.151656 to
0.000002 units. The force probe's sampled velocities match to six decimal
places and its position differences are at most 0.000004 units. Across the
four synthetic chain probes, 75 of 84 position/velocity readings match
exactly after treating signed zero as equal. These results do not establish
full object parity or cover actual player pickup and changing link counts.

## Link insertion and removal

A paired synthetic probe now deletes the top joint, inserts a link, reconnects
the chain, removes that link and reconnects it again while applying force.
Both engines report body counts of 5, 6 and 5, and all **52/52** sampled
readings match within 1e-5. This checks one insertion and removal sequence;
it does not run the actual object's input, player pickup or repeated retraction.
The ignored fixture and retail baseline are `tests/physics/chain_resize.gm`
and `tests/physics/chain_resize-retail.json`. Run the saved comparison with
`python3 networking/agent-work/middleware/compare_chain_resize.py`.

The object calls both body and PhysicsData `putToSleep`. The retail body method
table does not register that name, while the multibody data method does. A
paired body probe shows the body call leaves an awake body's velocity unchanged;
OpenEgg follows that observed behavior. The PhysicsData call is implemented
separately and puts its bodies to sleep.
