#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include "../Core/Camera.h"

namespace CR {
    // قراءة الوقت الدقيق بالثواني لتوقيت الحركات
    double clockSeconds();

    // مدد الحركات والثوابت الهندسية للغرفة
    constexpr float airlockDuration = 2.0f;
    constexpr float radarPeriod = 4.0f;
    constexpr float fanPeriod = 2.0f;
    constexpr float dishPeriod = 12.0f;
    constexpr float panelPeriod = 12.0f;
    constexpr float pi = 3.14159265f;

    // أبعاد ومقياس النموذج داخل عالم المشروع
    constexpr float originX = -130.0f, originZ = -110.0f;
    constexpr float leftX = -38.1f, rightX = 35.8f;
    constexpr float backZ = -27.8f, frontZ = 48.0f;
    constexpr float zoneSize = 150.0f, edgeGap = 0.5f;
    constexpr float modelWidth = rightX - leftX;
    constexpr float modelDepth = frontZ - backZ;
    constexpr float longestSide = modelWidth > modelDepth ? modelWidth : modelDepth;
    constexpr float stationScale = (zoneSize - 2 * edgeGap) / longestSide;
    constexpr float centerX = (leftX + rightX) * 0.5f;
    constexpr float centerZ = (backZ + frontZ) * 0.5f;

    constexpr float modelX = originX - stationScale * centerX;
    constexpr float modelZ = originZ - stationScale * centerZ;
    constexpr float margin = 1.5f / stationScale;
    constexpr float minEyeY = 2.0f / stationScale;

    constexpr float floorY = 0.10f;
    constexpr float doorHalfWidth = 5.0f;
    constexpr float doorHeight = 9.0f;
    constexpr float tileSize = 8.0f;

    struct ModelPosition { float x, y, z; };
    struct PointXZ { float x, z; };
    struct Lamp { float x, y, z; };

    extern const PointXZ roomPlan[8];
    extern const Lamp frontLamps[4];
    extern const float ceilingRows[2];

    // تحويل موقع الكاميرا من إحداثيات العالم إلى إحداثيات النموذج
    ModelPosition cameraInModel(const Camera& cam);

    // الألوان الأساسية للمواد المعدنية
    void metal();
    void steel();
    void trim();

    // أدوات الرسم الهندسية المساعدة
    void drawPrism(const PointXZ points[], int count, float bottom, float top);
    void drawBox(float x1, float x2, float y1, float y2, float z1, float z2);
    void tube(GLUquadric* q, char axis, float x, float y, float z, float radius, float length);
    void joint(GLUquadric* q, float x, float y, float z, float radius);

    // تفعيل وإيقاف الانبعاث الذاتي (للشاشات والمصابيح)
    void beginEmission();
    void endEmission();
}