#pragma once
#include <windows.h>
#include <gl/gl.h>

namespace EnvFogAndLighting {
    // تهيئة إعدادات الضباب الأولية
    void initFog();

    // تفعيل/إيقاف الضباب حسب الحالة
    void setFogEnabled(bool enabled);

    // تحديث الإضاءة والضباب حسب العمق وموقع الكاميرا
    void updateLightingByDepth(float camX, float camY, float camZ);
}