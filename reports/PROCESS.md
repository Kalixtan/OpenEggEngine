# Process methods

`Platformer_Main.getNumCellsX` and `getNumCellsY` read the native process
grid dimensions, initialized to 16 and 9 in the PS3 constructor. A headless
retail comparison passed for both values and confirmed the methods are absent
from `Video` and an ordinary process. Other process configurations have not
been tested.
