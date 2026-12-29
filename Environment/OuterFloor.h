#pragma once
#include <windows.h>
#include <gl/gl.h>

namespace EnvOuterFloor {
    // رسم امتداد أرضي ضخم (-1200 إلى +1200) لإلغاء أي قص للأرضية في الأفق
    void draw();
}