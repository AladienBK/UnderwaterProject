#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include "../Core/Camera.h"

namespace CR {
    // قراءة الوقت الدقيق بالثواني لتوقيت الحركات
    double clockSeconds();
    // الزمن ضمن دورة جهاز واحد، قبل تحويل النتيجة من double إلى float.
    float animationCycle(double elapsedSeconds, float period);

    // مدد الحركات والثوابت الهندسية للغرفة
    const float airlockDuration = 2.0f;
    const float radarPeriod = 4.0f;
    const float fanPeriod = 2.0f;
    const float dishPeriod = 12.0f;
    const float panelPeriod = 12.0f;
    const float pi = 3.14159265f;

    // أبعاد ومقياس النموذج داخل عالم المشروع
    const float originX = -130.0f, originZ = -110.0f;
    const float leftX = -38.1f, rightX = 35.8f;
    const float backZ = -27.8f, frontZ = 48.0f;
    const float zoneSize = 150.0f, edgeGap = 0.5f;
    const float modelWidth = rightX - leftX;
    const float modelDepth = frontZ - backZ;
    const float longestSide = modelWidth > modelDepth ? modelWidth : modelDepth;
    const float stationScale = (zoneSize - 2 * edgeGap) / longestSide;
    const float centerX = (leftX + rightX) * 0.5f;
    const float centerZ = (backZ + frontZ) * 0.5f;

    const float modelX = originX - stationScale * centerX;
    const float modelZ = originZ - stationScale * centerZ;
    const float margin = 1.5f / stationScale;
    const float minEyeY = 2.0f / stationScale;

    const float floorY = 0.10f;
    const float doorHalfWidth = 5.0f;
    const float doorHeight = 9.0f;
    const float tileSize = 8.0f;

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
    // bottom بداية أول شق، وspacing المسافة بين بدايات الشقوق.
    void horizontalSlots(float left, float right, float bottom, float spacing,
        float height, float back, float front, int count);
    void joint(GLUquadric* q, float x, float y, float z, float radius);

    // تفعيل وإيقاف الانبعاث الذاتي (للشاشات والمصابيح)
    void beginEmission();
    void endEmission();
}