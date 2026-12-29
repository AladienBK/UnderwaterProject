#pragma once

namespace CRDoors {
    // حساب إزاحة ضلفة الباب عند الفتح
    float leafOffset(float opening);
    // رسم الباب المنزلق مع مصابيح الحالة وشريط الضغط
    void drawDoor(int serviceTex, float doorZ, float opening, bool facesChamberOuter, float pressureProgress);
    // رسم الصمام اليدوي الأحمر داخل حجرة الضغط
    void drawValve(float waterLevel);
}