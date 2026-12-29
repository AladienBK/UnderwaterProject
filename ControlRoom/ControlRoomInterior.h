#pragma once

namespace CRInterior {
    constexpr float radarRadius = 5.0f;
    constexpr float radarTop = 3.04f;
    constexpr float panelZ = -22.24f;
    constexpr float chairZ = -10.65f;
    constexpr float stationX = 18.0f, stationZ = 15.6f;
    constexpr float rackSpacing = 5.0f;
    extern const float pilotX[3];

    // رسم الأثاث والشاشات والخزائن الثابتة
    void drawInterior(int brushedTex, bool alarm);
    // رسم الرسوميات المتحركة على الشاشات والمؤشرات والرادار
    void drawInteriorMotion(bool emergency, float roomTime, float radarAngle,
        float outerOpen, float innerOpen, bool equalizing, bool entering);
    // رسم الغطاء الزجاجي ومؤشر المسح الدوار للرادار
    void drawRadarCover(float angle, bool alarm);
}