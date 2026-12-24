#ifndef PATH_PATHSTARTTYPE_H
#define PATH_PATHSTARTTYPE_H

// A start point's kind (tPathStartpoint::Type). [O] On Tour's enum tPathStartType, names and values; [U] retail fits:
// cSSXScriptEngine::FillOrientationFromStartPointInfo places a rider at its kPATH_START_Default point, and
// cRider::putAtDropOffBC, cPathSys_getNearestSessionPoint and the map screen's session list use kPATH_START_Session.
enum tPathStartType {
    kPATH_START_Null = 0,
    kPATH_START_Default = 1,
    kPATH_START_Session = 2,
    kPATH_START_Num = 3
};

#endif
