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
    float yaw;         // زاوية الدوران يمين ويسار
    float pitch;       // زاوية النظر للأعلى والأسفل
    float speed;       // سرعة المشي العادية
    float sprintSpeed; // سرعة المشي عند الضغط على Shift
    float eyeHeight;   // الارتفاع الحالي فوق سطح الأرض (يُعدَّل عبر E و Q)

    int lastMouseX, lastMouseY;
    bool firstMouse;

    // متغيرات وضع كاميرات المراقبة (الأزرار 1-9) وحفظ آخر موقع مشي (للعودة بالزر 0)
    bool inPresetView;
    float savedX, savedY, savedZ;
    float savedYaw, savedPitch;

    // قائمة بجميع صناديق التصادم في العالم
    std::vector<ColliderBox> colliders;

    // فحص التصادم عند انتقال الكاميرا إلى نقطة جديدة
    bool canMoveTo(float newX, float newY, float newZ);

    // حفظ موقع المشي الحالي والانتقال إلى وضعية عرض جاهزة موجهة نحو هدف معين
    void enterPresetView(float camX, float camY, float camZ, float targetX, float targetY, float targetZ);

    // معالجة أزرار الأرقام (0-9) للانتقال بين زوايا المشاهدة والعودة للمشي
    void handleViewPresets(bool keys[256]);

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