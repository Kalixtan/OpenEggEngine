# Entity culling

The retail draw dispatcher at `0x4c360` traverses its drawable entities and
checks visibility, draw enablement and draw-list availability. It does not
reject them using recorded screen extents. In a headless PS3 probe, an enabled
entity with extents on another screen still received its draw callback. OpenEgg
previously filtered it out; both engines now draw it, with and without an
explicit draw-map entry. The tutorial boot smoke test passes. The full affected
level and pixel output have not yet been compared.

Retail initializes the four recorded screen extents to -9999999. Those values,
explicitly assigned extents and `isOnScreen` readings now match the retail
probe. OpenEgg also synchronizes extents between entity handles and their
script tables.

Retail `isInView` reads an internal flag at entity offset `0x0b`, initialized
to zero. OpenEgg now reads a corresponding flag instead of recomputing a
camera/AABB overlap. Synthetic retail probes match after initialization and
after 30 frames with an enabled body. In a tutorial capture using the retail
executable, all 232 enumerated entities returned zero. That capture used an
extracted folder later found to contain modified scripts and logged missing
controller-icon assets, so it is not a valid retail-game baseline. A repeat
using scripts extracted from the supplied archives again returned zero for all
232 entities; some audio and controller-icon files were unavailable. The flag's
full update path remains untraced, and OpenEgg currently has no corresponding
flag writer. This is not complete culling parity.

The Ghidra server assembly confirms the getter loads byte `+0x0b` at
`0x9bd70` and converts it to a boolean. The shared entity constructor clears
that byte at `0xbfd10`. The enable/disable handler writes byte `+0x0d`, while
the draw dispatcher checks `+0x0a` and `+0x0d`; neither establishes an
`isInView` update. A search of disassembled direct byte stores at offset
`0x0b` found the constructor and unrelated candidates, but indirect stores
and copies have not been ruled out. There is no evidence yet for when the
flag can become nonzero.

The draw sweep walks the entity registry without the former screen cache;
performance in large levels has not been measured.

Retail's entity enable handler at `0xc02f8` adds or removes eligible entities
from the draw map. The renderer also checks the enabled byte before drawing.
OpenEgg previously drew disabled entities if they retained a physics body or
were explicitly in the draw map. A retail probe now matches for enabled,
disabled and re-enabled states, including explicit draw-map insertion while
disabled. A separate visible/invisible/restored probe also matches.
The native player submission observes the same enabled gate. In a paired
tutorial probe, the player disappeared while disabled on both engines. At the
sampled tick, position and velocity matched to the printed precision. The
capture used archive-extracted scripts, but some audio and controller-icon files
were unavailable; it is not a complete gameplay or pixel-parity test.

Retail also invokes script draw callbacks on custom entities created through
`createEntityAsPlayer`. OpenEgg previously diverted all such entities to the
native player renderer. The native path now targets `Platformer_Player`; a
custom-player probe matches retail across enabled and invisible transitions.

A disabled body can retain a newly assigned velocity while remaining asleep.
It resumes with that velocity when enabled, and a collision can wake it while
disabled. OpenEgg previously woke it on assignment. Body and PhysicsData
velocity-setter probes, a collision probe, and the tutorial sample now match
retail. In a separate probe, setting angular velocity did wake the disabled
body on both engines; the change therefore only affects linear velocity.
The existing physics suite matched 8,999/8,999 comparable readings;
33 were inconclusive, 11 local-only and 7 awaiting retail. This does not cover
every disabled-body interaction.

## Large-object callback probe

A headless retail/OpenEgg probe creates boxes with origins beyond each side
of the view and geometry extending toward the screen, plus centred and
fully off-screen controls. All six draw callbacks ran on both engines. This
checks callback dispatch only: it does not check pixels, native ground-cell
registration, or the missing ground in community level `8d525a89`.

The PS3 ground-registration trace at `0x1cd798` obtains physics bounds from
`0x302f8` and registers every intersected cell. The latter combines the
bounds of the physics data's bodies. This supports bounds-based registration,
but the helper's body-level calculations and the actual missing ground have
not yet been verified against OpenEgg.

## Rotated physics bounds

Retail calculates PhysicsData bounds from each body's transformed shapes.
OpenEgg previously added the body position to unrotated local bounds. A PS3
probe with a 20-by-2 box rotated 90 degrees returned x=28.99..31.01 and
y=-10.01..10.01; OpenEgg returned x=20..40 and y=-1..1. The corrected
calculation matches all four retail readings. These bounds feed entity screen
registration, but the reported community level still needs a visual recheck.

A follow-up headless retail comparison matched 16/16 bounds readings for
vertical, horizontal, offset and multiple-body boxes across positive and
negative cells. The six large-object draw-callback checks also still match.
These checks do not verify the pixels of the reported community level or all
possible culling cases.
