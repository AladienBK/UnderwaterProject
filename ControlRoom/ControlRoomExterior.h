#pragma once

namespace CRExterior {
    // رسم الدعامات، الخزانات، الأنابيب، المبردات، والواجهة
    void drawExterior(int serviceTex);
    // رسم المراوح الدوارة وطبق الرادار العلوي المتحرك
    void drawRoofMotion(int serviceTex, float fanAngle, float dishAngle);
}