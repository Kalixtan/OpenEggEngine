# Physics lookups

The PS3 registers all four methods on `MULTIBODYPHYSICSDATA`.

- `getBodyIndex(body)` returns its index or -1 if owned elsewhere.
- `getBodyBBox(index)` returns `(0, 0)` in retail, including invalid indices.
- `getEntitiesJoinedToMe()` returns an entity iterator. Multiple joints to
  the same entity produce multiple entries.
- `getNearestCollidingEntity(point)` returns the collider nearest the owner's
  first body. The traced retail code ignores the supplied point.

The initial and live-contact probes match 21/21 PS3 readings, excluding the
two completion markers. They cover empty results, two colliders, joint order,
duplicate and deleted joints, and body indices. Other edge cases remain
untested.
