# The camera triggers' shapes and actions (include/camera/trigger/): where the names and the layouts come from

**Tags.** *[O]* SSX On Tour's debug data; *[R]* retail's allocations, constructors and vtables.

Names, members, enums and their values, and the functions' signatures are On Tour's; every offset is retail's too.

| Type | Size | Retail's allocation *[R]* | Vtable |
|---|---|---|---|
| `cCTVolumeEllipse` | 0x2C | "Camera Sphere Trigger" | `cCTVolumeEllipse_vtbl` |
| `cCTVolumeBox` | 0x2C | "Camera Box Trigger" | `cCTVolumeBox_vtbl` |
| `cCTBoundObjEllipse` | 0x2C | "Camera Ellipse BoundObj" | `cCTBoundObjEllipse_vtbl` |
| `cCTBoundObjBox` | 0x2C | "Camera Box BoundObj" | `cCTBoundObjBox_vtbl` |
| `cCTBoundObjLine` | 0x44 | "Camera Line BoundObj" | `cCTBoundObjLine_vtbl` |
| `cCTBoundObjPoint` | 0x2C | "Camera Point BoundObj" | `cCTBoundObjPoint_vtbl` |
| `cCTSpline` | 0x58 | "Camera Trigger Spline" | its base's, `cCTObject_vtbl` |
| `cCTActionSwitchCam` | 0x10 | "Camera Switch Action" | its base's, `cCTAction_vtbl` |
| `cCTActionBoundedCam` | 0x34 | "Camera Bound Action" | `cCTActionBoundedCam_vtbl` |
| `cCTActionSpline` | 0x20 | "Camera Spline Action" | `cCTActionSpline_vtbl` |
| `cCTActionNone` | 0x8 | "Camera Action None" | its base's, `cCTAction_vtbl` |

`cCTVolume` has a vtable of its own (`cCTVolume_vtbl`); `cCTBoundObj` has none left in retail: nothing makes one, and the
compiler drops the store its constructor would do.

## The compiler's flags

- `-fno-rtti` (not set): `cCTSpline`, `cCTActionSwitchCam` and `cCTActionNone` have no virtual functions of their own. g++
  2.95 then uses the base's vtable, but only without run-time type information; with it each class gets its own. All 25
  functions of cameratriggervolumes.cpp match with `-fforce-addr -fno-rtti` and without the view of `cCTSpline` that
  `get_camspline` needs now.
- `-fforce-addr`: the shapes' functions are On Tour's code only with it. Before, they needed the coordinates written out
  one by one and the constant 1.0f in a variable.

## What EA's code does that looks wrong

- `cCTVolumeBox::boundBox` takes the largest of the box's half sizes; the corners of a box that is turned are further out.
- `cCTVolumeBox::containsPoint` leaves the roll out and has its rotations in another order than
  `cCTBoundObjBox::limitPoint`.
- `cCTVolume::getBoundaryPointClosestTo` counts its halvings with the natural logarithm instead of the one to the base of 2.
- `cCTBoundObjLine::limitPoint` does not stop at the ends of the line.
