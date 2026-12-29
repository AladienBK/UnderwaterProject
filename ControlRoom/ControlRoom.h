#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include "../Core/Camera.h"
#include "../Core/TextureManager.h"

// الكلاس الرئيسي المسؤول عن إدارة ورسم غرفة التحكم كاملةً
class ControlRoom {
public:
    // تهيئة الخامات وقوائم العرض (Display Lists)
    void init(TextureManager* texMgr);
    // تسجيل حواجز التصادم (Colliders) في الكاميرا
    void registerColliders(Camera& cam);
    // معالجة أزرار لوحة المفاتيح ('C' للطوارئ، 'O' لحجرة الضغط)
    void handleKey(bool keys[256]);
    // تحديث الحركات وحالة أبواب حجرة الضغط
    void update();
    // رسم الغرفة بالكامل (الهيكل، الداخل، الحركات، الشفافيات)
    void draw();

private:
    // مراحل عمل حجرة الضغط (Airlock)
    enum class Phase {
        Idle,           // ساكنة
        OpeningEntry,   // فتح باب الدخول
        WaitingEntry,   // انتظار دخول اللاعب للحجرة
        ClosingEntry,   // إغلاق باب الدخول
        Equalizing,     // معادلة الضغط (ملء أو تفريغ الماء)
        OpeningExit,    // فتح باب الخروج
        WaitingExit,    // انتظار خروج اللاعب
        ClosingExit,    // إغلاق باب الخروج
        Cancelling      // إلغاء العملية وإغلاق الباب
    };

    // بنية بيانات الباب المنزلق
    struct Door {
        float z;             // موقع الباب على المحور Z
        float opening = 0;   // نسبة الفتح (0 مغلق، 1 مفتوح)
        int colliderID = -1; // معرف حاجز التصادم الخاص بالباب
    };

    // تحميل الخامات الأربعة الخاصة بالغرفة
    void loadTextures();
    // بدء مرحلة جديدة من مراحل حجرة الضغط
    void startPhase(Phase next, double startSeconds);
    // تحديث زوايا الحركات المستمرة (رادار، مراوح، طبق)
    void updateAnimations(double elapsedSeconds);

    // دوال مساعدة للرسم تستدعي الملفات المقسمة
    void drawStructure() const;
    void drawRoom() const;
    void drawAirlock() const;
    void drawExterior() const;
    void drawRoofMotion() const;
    void applyStationLight() const;
    void drawLamps() const;
    void drawInterior(bool alarm) const;
    void drawInteriorMotion() const;
    void drawDoor(const Door& door) const;
    void drawGlass(const float view[]) const;
    void drawValve() const;
    void drawWater(const float view[]) const;

    TextureManager* texManager = nullptr;
    Camera* player = nullptr;

    // معرفات الخامات (Textures)
    int hullTexture = -1;
    int deckTexture = -1;
    int brushedTexture = -1;
    int serviceTexture = -1;

    // معرف قوائم العرض (Display Lists) للأداء العالي
    GLuint structureList = 0;

    // متغيرات حالة حجرة الضغط
    Door outerDoor{ 40.0f };
    Door innerDoor{ 24.0f };
    Phase phase = Phase::Idle;
    double phaseStart = 0.0;
    double animationStart = 0.0;
    bool entering = true;
    bool reachedEntry = false;
    float waterLevel = 1.0f;
    float pressureProgress = 0.0f;

    // متغيرات حالة الطوارئ والأزرار
    bool emergency = false;
    bool wasOPressed = false;
    bool wasCPressed = false;

    // زوايا وأوقات الحركات المستمرة
    float roomTime = 0.0f;
    float radarAngle = 0.0f;
    float fanAngle = 0.0f;
    float dishAngle = 0.0f;
};