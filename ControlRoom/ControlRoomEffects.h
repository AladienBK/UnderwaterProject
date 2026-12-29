#pragma once
#include "../Core/Camera.h"

namespace CREffects {
    // تطبيق إضاءة المحطة الداخلية (زرقة هادئة أو أحمر نابض للطوارئ)
    void applyStationLight(bool emergency, float roomTime);
    // رسم مصابيح السقف والواجهة
    void drawLamps(bool emergency, float roomTime);
    // رسم الزجاج الشفاف مرتباً من الأبعد للأقرب
    void drawGlass(const float view[], float outerDoorZ, float innerDoorZ,
        float outerOpen, float innerOpen, float radarAngle, bool emergency);
    // رسم الماء والفقاعات داخل حجرة الضغط أثناء المعادلة
    void drawWater(const float view[], const Camera* player, bool equalizing,
        float waterLevel, float pressureProgress);
}