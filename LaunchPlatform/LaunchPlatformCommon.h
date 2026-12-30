#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>

// ثابت باي لتحويل الزوايا من الراديان إلى الدرجات
static const float LP_PI = 3.14159265f;

// إحداثيات مركز منطقة بشير في العالم (تُستخدم للتحويل بين المحلي والعالمي)
static const float LP_WORLD_X = -130.0f;
static const float LP_WORLD_Y = 0.0f;
static const float LP_WORLD_Z = 120.0f;

// مواقع أبراج الإنارة الأربعة المستقلة حول المنصة
static const float LP_LIGHT_TOWERS[4][2] = {
    { -66.0f, -66.0f },
    { 66.0f, -66.0f },
    { -66.0f,  66.0f },
    { 66.0f,  66.0f }
};

// بنية تمثل فقاعة أو جزيء دخان يخرج أسفل الصاروخ أثناء الإطلاق
struct RocketParticle {
    float x, y, z;      // موقع الجزيء المحلي
    float vx, vy, vz;   // سرعة الجزيء على المحاور الثلاثة
    float size;         // نصف قطر الجزيء
    float life;         // العمر المتبقي من 1.0 إلى 0.0 (للشفافية Alpha)
    bool active;        // هل الجزيء ظاهر حالياً؟
};

// دوال رسم ومساعدة مشتركة بين ملفات منصة الإطلاق
namespace LPCommon {
    void bindTex(int texID);
    void setEmissive(float r, float g, float b);
    void resetEmissive();
    void drawBox(float w, float h, float d, float repX = 1.0f, float repY = 1.0f);
    void drawCylinderY(GLUquadric* quadric, float baseR, float topR, float height, int slices = 20);
}