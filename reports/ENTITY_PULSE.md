# Entity pulse callback

`BaseNotePlant.gm` calls `pulse()` on the touching entity. The player script
provides that callback, but not every entity does. Retail's null-call dispatch
returns null when the member is absent; OpenEgg's strict checker confused that
case with the unrelated `PulsePerc.pulse` binding and displayed a warning.

On the unmodified PS3 executable and OpenEgg, a synthetic entity with no
`pulse` returns null, while one with a script-provided callback runs it once.
The full level and the identity of the entity in the reported collision have
not been verified.
