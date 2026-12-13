# Process methods

`Platformer_Main.getNumCellsX` and `getNumCellsY` read the native process
grid dimensions, initialized to 16 and 9 in the PS3 constructor. A headless
retail comparison passed for both values and confirmed the methods are absent
from `Video` and an ordinary process. Other process configurations have not
been tested.

During a retail process-list reset, a parent destructor can still call a
previously obtained child handle, even though name lookup and running-state
queries no longer find that child. OpenEgg now retains those handles until
all reset destructors finish. Nine observed results match a headless retail
probe. In a direct-launch editor check, both save-and-exit and discard-and-exit
reached the title screen without the two previously observed teardown errors.
A subsequent headless check used the normal menu to create a level, placed
an object, and exercised both Save and Don’t Save on exit. Both returned to
the editor menu, accepted Cancel to return home, and logged no script
exceptions. This does not cover every level or controller configuration.
