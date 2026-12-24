#ifndef CAMERA_TRIGGER_CAMERATRIGGERFACTORY_H
#define CAMERA_TRIGGER_CAMERATRIGGERFACTORY_H

// camera/trigger/cameratriggerfactory.cpp: its functions and data outside a class.

struct CameraCollisionCallback;
struct nash_Cell;

extern "C" void descend(nash_Cell* node, CameraCollisionCallback* ctx);
extern "C" void func_00175A20(int init, int prio);
extern "C" void func_00177650(int initialize, int priority);
extern "C" void func_00178F58(int initialize, int priority);
extern "C" void func_00179798(int initialize, int priority);

#endif // CAMERA_TRIGGER_CAMERATRIGGERFACTORY_H
