# REALPOINT

The PS3 `REALPOINT_MakeRandomDir` and `getRef` entries return a script
exception. OpenEgg now binds them with the same result.

The PS3 arithmetic methods modify the point and then return a script
exception. OpenEgg implements the traced operations, including the scalar
angle form of addition and subtraction. A retail `plusEquals(0)` probe
confirmed the calling script stops; OpenEgg also stops that call and its
observer saw the point's length change from zero to one. The retail error
screen prevented the observer from measuring the changed point, so mutation
results still need retail verification.
Headless probes also confirmed that `minusEquals`, `timesEquals`, and
division by zero stop the calling script on both engines. The two stubs
were checked separately against retail.

All four arithmetic methods are bound. Scalar angle conversion for large
integer inputs and mutation results have not yet been verified against retail.
