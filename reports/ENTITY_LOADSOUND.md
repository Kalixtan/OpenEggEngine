# ThePeopleMC loadSound call

`ThePeopleMC.gm` calls `this.loadSound(path)` during construction. The
installed base script does not define that method. A headless probe on the
unmodified PS3 executable found no `loadSound` member on an `ENTITYBASE` or
its script table; `Audio.loadSound` is a separate binding. Calling the absent
entity member returned null and execution continued. OpenEgg's strict checker
incorrectly reported the unrelated audio binding as a missing entity method.

Retail VM call dispatch at `0x000f31f0` returns null for a null callee. OpenEgg
now allows this specific entity call through to its existing null-call handling.
The member-presence and call-return probes match retail with strict mode on.
The probes do not establish whether the full level works or when its sound is
loaded by other code.
