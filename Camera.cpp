#include "Camera.h"
#include <math.h>

Camera::Camera() {
    // موقع البداية في منتصف الساحة أمام المناطق الأربعة
    x = 0.0f;
    y = 6.0f;
    z = 220.0f;
    yaw = 0.0f;
    pitch = 0.0f;
    speed = 0.06f; // سرعة مشي إنسان هادئة وطبيعية تحت الماء

    lastMouseX = 0;
    lastMouseY = 0;
    firstMouse = true;
}

// إضافة صندوق تصادم جديد وإرجاع رقمه (ID)
int Camera::addCollider(float minX, float maxX, float minY, float maxY, float minZ, float maxZ, bool active) {
    ColliderBox box = { minX, maxX, minY, maxY, minZ, maxZ, active };
    colliders.push_back(box);
    return (int)colliders.size() - 1;
}

// تفعيل أو تعطيل صندوق تصادم (تُستخدم للأبواب: false = مفتوح، true = مغلق)
void Camera::setColliderActive(int id, bool active) {
    if (id >= 0 && id < (int)colliders.size()) {
        colliders[id].isActive = active;
    }
}

void Camera::clearColliders() {
    colliders.clear();
}

// فحص التصادم مع حدود العالم + الجرف السحيق + جميع الصناديق المفعّلة
bool Camera::canMoveTo(float newX, float newY, float newZ) {
    // 1. حدود العالم الخارجية (600x600) مع التوقف قبل حافة الجرف السحيق على اليمين (X = 220)
    if (newX < -280.0f) return false;
    if (newX > 215.0f) return false; // التوقف عند حافة الجرف السحيق
    if (newZ < -280.0f || newZ > 280.0f) return false;

    // 2. فحص التصادم ثلاثي الأبعاد مع المجسمات
    float margin = 1.5f;
    for (size_t i = 0; i < colliders.size(); i++) {
        const ColliderBox& b = colliders[i];
        if (!b.isActive) continue;

        if (newX > b.minX - margin && newX < b.maxX + margin &&
            newY > b.minY - margin && newY < b.maxY + margin &&
            newZ > b.minZ - margin && newZ < b.maxZ + margin) {
            return false;
        }
    }
    return true;
}

// معالجة حركة المشي مع النزول والصعود التلقائي على المنحدر (منخفض جواد)
void Camera::handleKeyboard(bool keys[256], float groundHeight) {
    float nextX = x;
    float nextZ = z;
    float nextY = y;

    float forwardX = sinf(yaw);
    float forwardZ = -cosf(yaw);
    float rightX = cosf(yaw);
    float rightZ = sinf(yaw);

    // حركة للأمام والخلف
    if (keys['W'] || keys[VK_UP]) {
        nextX += forwardX * speed;
        nextZ += forwardZ * speed;
    }
    if (keys['S'] || keys[VK_DOWN]) {
        nextX -= forwardX * speed;
        nextZ -= forwardZ * speed;
    }

    // حركة لليسار واليمين
    if (keys['A'] || keys[VK_LEFT]) {
        nextX -= rightX * speed;
        nextZ -= rightZ * speed;
    }
    if (keys['D'] || keys[VK_RIGHT]) {
        nextX += rightX * speed;
        nextZ += rightZ * speed;
    }

    // صعود وهبوط يدوي (اختياري للاستكشاف)
    bool flyingUp = false;
    if (keys['E'] && nextY < 80.0f) { nextY += 0.15f; flyingUp = true; }
    if (keys['Q']) { nextY -= 0.15f; }

    // الحل الرئيسي: إذا لم يضغط المستخدم E للصعود، تجعل الكاميرا تتبع سطح الأرض تلقائياً
    // وتنزل مع المنحدر إلى منخفض جواد (-28) بسلاسة!
    float eyeHeight = 4.5f;
    float targetY = groundHeight + eyeHeight;
    if (!flyingUp) {
        // نزول/صعود تدريجي ناعم نحو ارتفاع الأرض الحقيقي
        nextY = y + (targetY - y) * 0.15f;
    }
    if (nextY < groundHeight + 2.0f) {
        nextY = groundHeight + 2.0f;
    }

    // فحص التصادم لكل محور بشكل منفصل
    if (canMoveTo(nextX, y, z)) x = nextX;
    if (canMoveTo(x, y, nextZ)) z = nextZ;
    if (canMoveTo(x, nextY, z)) y = nextY;
}

// دوران الكاميرا عند الضغط المستمر بالماوس (الأكثر عملية في Win32)
void Camera::handleMouse(int mouseX, int mouseY, bool isClicked) {
    if (isClicked) {
        if (firstMouse) {
            lastMouseX = mouseX;
            lastMouseY = mouseY;
            firstMouse = false;
        }
        yaw += (mouseX - lastMouseX) * 0.004f;
        pitch -= (mouseY - lastMouseY) * 0.004f;

        if (pitch > 1.2f)  pitch = 1.2f;
        if (pitch < -1.2f) pitch = -1.2f;

        lastMouseX = mouseX;
        lastMouseY = mouseY;
    }
    else {
        firstMouse = true;
    }
}

void Camera::apply() {
    float lookX = x + sinf(yaw) * cosf(pitch);
    float lookY = y + sinf(pitch);
    float lookZ = z - cosf(yaw) * cosf(pitch);
    gluLookAt(x, y, z, lookX, lookY, lookZ, 0.0f, 1.0f, 0.0f);
}