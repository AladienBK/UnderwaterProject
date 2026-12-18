#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include <vector>

// بنية صندوق التصادم ثلاثي الأبعاد (AABB)
struct ColliderBox {
    float minX, maxX;
    float minY, maxY; // للتحكم بالارتفاع (مثلاً للمرور تحت منصة الصاروخ)
    float minZ, maxZ;
    bool isActive;    // لتفعيل أو إيقاف التصادم (مفيد جداً للأبواب المفتوحة/المغلقة)
};

class Camera {
private:
    float x, y, z;
    float yaw;      // زاوية الدوران يمين ويسار
    float pitch;    // زاوية النظر للأعلى والأسفل
    float speed;    // سرعة المشي

    int lastMouseX, lastMouseY;
    bool firstMouse;

    // قائمة بجميع صناديق التصادم في العالم
    std::vector<ColliderBox> colliders;

    // فحص التصادم عند انتقال الكاميرا إلى نقطة جديدة
    bool canMoveTo(float newX, float newY, float newZ);

public:
    Camera();

    // --- توابع إدارة التصادم (متاحة لجميع أعضاء الفريق) ---
    // إضافة حاجز ثلاثي الأبعاد وإرجاع رقمه (ID) للتحكم به لاحقاً
    int addCollider(float minX, float maxX, float minY, float maxY, float minZ, float maxZ, bool active = true);
    // تفعيل أو تعطيل حاجز معين (مثلاً: setColliderActive(doorID, false) عند فتح الباب)
    void setColliderActive(int id, bool active);
    // مسح جميع الحواجز (في حال لزم الأمر)
    void clearColliders();

    // --- توابع التحكم بالكاميرا ---
    void handleKeyboard(bool keys[256], float groundHeight);
    void handleMouse(int mouseX, int mouseY, bool isClicked);
    void apply();

    // توابع مساعدة لمعرفة موقع الكاميرا (لحساب الظلام عند منطقة جواد)
    float getX() const { return x; }
    float getY() const { return y; }
    float getZ() const { return z; }
};