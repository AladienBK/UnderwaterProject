#pragma once

namespace CRInterior {
    const float radarRadius = 5.0f;
    const float radarTop = 3.04f;
    const float panelZ = -22.24f;
    const float chairZ = -10.65f;
    const float stationX = 18.0f, stationZ = 15.6f;
    const float rackSpacing = 5.0f;
    extern const float pilotX[3];

    // إعدادات المظهر. القيم الحالية تحافظ على الشكل السابق.
    enum ScreenId { SignalScreen, DepthScreen, SiteMapScreen, SupplyScreen, SystemScreen, ScreenCount };
    enum ColorRole { Background, Primary, Signal, Accent, Dim };
    const float normalPalette[5][3] = {  // كل صف RGB، والقيم من صفر إلى واحد.
        { 0.012f, 0.055f, 0.088f }, // Background خلفية الشاشة
        { 0.24f, 0.87f, 1 },        // Primary الكتابة الأساسية
        { 0.24f, 1, 0.64f },        // Signal الإشارات والرادار
        { 1, 0.68f, 0.18f },        // Accent التمييز
        { 0.045f, 0.20f, 0.25f }   // Dim الشبكة والعناصر الخافتة
    };
    const float alarmPalette[5][3] = {   // نفس ترتيب الأدوار في وضع الطوارئ.
        { 0.105f, 0.012f, 0.009f }, { 1, 0.37f, 0.07f },
        { 1, 0.105f, 0.045f }, { 1, 0.59f, 0.14f }, { 0.29f, 0.045f, 0.013f }
    };
    const char* const screenTitles[] = { "01  SIGNAL", "02  DEPTH", "03  SITE MAP", "04  SUPPLY", "05  SYSTEM" };
    const char* const emergencyTitle = "05  ALERT";
    const char* const deskTitles[] = { "NAV", "SONAR", "COMMS", "STATION A", "STATION B" };
    const char* const rackTitles[] = { "NET 01", "CPU 02", "LOG 03" };
    const char* const meterTitles[] = { "BAR", "O2", "TEMP", "PWR" };
    const float waveAmplitude = 0.84f, waveDetailAmplitude = 0.32f;
    const float meterNeedleSwing = 11, deskNeedleSwing = 8;
    const float warningPeriod = 0.5f, warningOnTime = 0.22f;

    // رسم الأثاث والشاشات والخزائن الثابتة
    void drawInterior(int brushedTex, bool alarm);
    // رسم الرسوميات المتحركة على الشاشات والمؤشرات والرادار
    void drawInteriorMotion(bool emergency, float roomTime, float radarAngle,
        float outerOpen, float innerOpen, bool equalizing, bool entering);
    // رسم الغطاء الزجاجي ومؤشر المسح الدوار للرادار
    void drawRadarCover(float angle, bool alarm);
    // شكل الأحرف A..Z ثم 0..9 ثم النقطة والنسبة، خمسة أعمدة لكل حرف.
    const unsigned char glyphs[][5] = {
        { 62,9,9,9,62 },{ 127,73,73,73,54 },{ 62,65,65,65,34 },
        { 127,65,65,34,28 },{ 127,73,73,73,65 },{ 127,9,9,9,1 },
        { 62,65,73,73,122 },{ 127,8,8,8,127 },{ 65,65,127,65,65 },
        { 32,64,65,63,1 },{ 127,8,20,34,65 },{ 127,64,64,64,64 },
        { 127,2,12,2,127 },{ 127,4,8,16,127 },{ 62,65,65,65,62 },
        { 127,9,9,9,6 },{ 62,65,81,33,94 },{ 127,9,25,41,70 },
        { 70,73,73,73,49 },{ 1,1,127,1,1 },{ 63,64,64,64,63 },
        { 31,32,64,32,31 },{ 63,64,56,64,63 },{ 99,20,8,20,99 },
        { 3,4,120,4,3 },{ 97,81,73,69,67 },
        { 62,81,73,69,62 },{ 0,66,127,64,0 },{ 66,97,81,73,70 },
        { 33,65,69,75,49 },{ 24,20,18,127,16 },{ 39,69,69,69,57 },
        { 60,74,73,73,48 },{ 1,113,9,5,3 },{ 54,73,73,73,54 },
        { 6,73,73,41,30 },{ 0,0,96,0,0 },{ 99,19,8,100,99 }
    };
}
