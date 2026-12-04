// pc/classic.cpp: the master switch `classic` (see classic.h; round M2). Host build only.
#include "classic.h"

#include "../host/plat/hostlog.h"
#include "../host/plat/settings.h"

extern "C" int PcClassic(void)
{
    static int sClassic = -1;
    if (sClassic < 0) {
        sClassic = PlatSettingInt("classic", 0) == 1;
        if (sClassic)
            HostLog("pc", "classic = 1: every pc/ feature at its classic value (the PS2's behaviour)");
    }
    return sClassic;
}

extern "C" const char* PcSettingOr(const char* key, const char* classicValue)
{
    return PcClassic() ? classicValue : PlatSetting(key);
}
