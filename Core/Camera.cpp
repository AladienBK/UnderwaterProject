#include "Camera.h"
#include <math.h>

Camera::Camera() {
    // موقع البداية في منتصف الساحة أمام المناطق الأربعة
    x = 0.0f;
    y = 6.0f;
    z = 220.0f;
    yaw = 0.0f;
    pitch = 0.0f;

    speed = 0.20f;       // سرعة المشي العادية (أسرع وأكثر سلاسة)
    sprintSpeed = 0.50f; // سرعة المشي السريع مع زر Shift
    eyeHeight = 4.5f;    // الارتفاع الافتراضي فوق سطح الأرض

    lastMouseX = 0;
    lastMouseY = 0;
    firstMouse = true;

    inPresetView = false;
    savedX = x; savedY = y; savedZ = z;
    savedYaw = yaw; savedPitch = pitch;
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

// حفظ موقع المشي والانتقال إلى وضعية عرض جاهزة موجهة بدقة نحو نقطة الهدف
void Camera::enterPresetView(float camX, float camY, float camZ, float targetX, float targetY, float targetZ) {
    // نحفظ موقع المشي مرة واحدة فقط عند الخروج من وضع المشي إلى وضع المراقبة
    if (!inPresetView) {
        savedX = x;
        savedY = y;
        savedZ = z;
        savedYaw = yaw;
        savedPitch = pitch;
        inPresetView = true;
    }

    x = camX;
    y = camY;
    z = camZ;

    // حساب زوايا yaw و pitch لتتجه الكاميرا مباشرة نحو نقطة الهدف
    float dx = targetX - camX;
    float dy = targetY - camY;
    float dz = targetZ - camZ;
    float distXZ = sqrtf(dx * dx + dz * dz);

    yaw = atan2f(dx, -dz);
    pitch = atan2f(dy, distXZ > 0.001f ? distXZ : 0.001f);

    // تقييد pitch ضمن نفس حدود الماوس حتى لا تقفز الكاميرا عند تحريكها
    if (pitch > 1.4f)  pitch = 1.4f;
    if (pitch < -1.4f) pitch = -1.4f;
}

// فحص أزرار الأرقام (0-9) للانتقال بين كاميرات المراقبة والمواقع
// فحص أزرار الأرقام (0-9) للانتقال بين كاميرات المراقبة والمواقع
void Camera::handleViewPresets(bool keys[256]) {
    // 1 - 4: زوايا مرتفعة بالمتوسط (135) وبُعد متوازن (±230) موجهة لمنتصف الأرض (0, 0, 0)
    if (keys['1']) enterPresetView(-230.0f, 135.0f, -230.0f, 0.0f, 0.0f, 0.0f);
    else if (keys['2']) enterPresetView(230.0f, 135.0f, -230.0f, 0.0f, 0.0f, 0.0f);
    else if (keys['3']) enterPresetView(230.0f, 135.0f, 230.0f, 0.0f, 0.0f, 0.0f);
    else if (keys['4']) enterPresetView(-230.0f, 135.0f, 230.0f, 0.0f, 0.0f, 0.0f);

    // 5: فوق منتصف الساحة بارتفاع متوسط (160) موجه مباشرة نحو منتصف الأرض (0, 0, 0)
    else if (keys['5']) enterPresetView(0.0f, 160.0f, 20.0f, 0.0f, 0.0f, 0.0f);

    // 6: منطقة عمر - غرفة التحكم (-130, 0, -110)
    else if (keys['6']) enterPresetView(-65.0f, 38.0f, 15.0f, -130.0f, 15.0f, -110.0f);

    // 7: منطقة أحمد - معمل الأحياء (120, 0, -110)
    else if (keys['7']) enterPresetView(55.0f, 38.0f, 5.0f, 120.0f, 15.0f, -110.0f);

    // 8: منطقة بشير - منصة الإطلاق (-130, 0, 120)
    else if (keys['8']) enterPresetView(-45.0f, 40.0f, 210.0f, -130.0f, 18.0f, 120.0f);

    // 9: منطقة جواد - حطام السفينة (132, -28, 120)
    else if (keys['9']) enterPresetView(55.0f, 12.0f, 200.0f, 132.0f, -18.0f, 120.0f);

    // 0: العودة إلى آخر مكان ووضعية مشي كنت فيها
    else if (keys['0'] && inPresetView) {
        x = savedX;
        y = savedY;
        z = savedZ;
        yaw = savedYaw;
        pitch = savedPitch;
        inPresetView = false;
    }
}

// فحص التصادم مع حدود العالم + الجرف السحيق + جميع الصناديق المفعّلة
bool Camera::canMoveTo(float newX, float newY, float newZ) {

    // 1. منع الخروج خارج حدود الخريطة (صندوق الرسم)
    const float WORLD_LIMIT = 240.0f;
    if(newX < -280.0f || newX > 280.0f || newZ < -280.0f || newZ > 280.0f) {
        return false;
    }

    float r = 1.5f;         // نصف قطر جسم اللاعب (للمنع من الاقتراب الزائد واختراق الجدران)
    float clearance = 7.0f; // المسافة الإضافية المطلوبة فوق أي كائن لتجاوزة (الكمبيوترات/الطاولات)

    for (size_t i = 0; i < colliders.size(); i++) {
        const ColliderBox& b = colliders[i];
        if (!b.isActive) continue;

        bool hitX = (newX + r > b.minX) && (newX - r < b.maxX);
        bool hitZ = (newZ + r > b.minZ) && (newZ - r < b.maxZ);
        // نزيد b.maxY بـ clearance حتى لا تمر الكاميرا فوق الكائنات وتبدو كأنها تخترقها
        bool hitY = (newY > b.minY - 0.5f) && (newY < b.maxY + clearance);

        if (hitX && hitY && hitZ) {
            return false; // يوجد تصادم، امنع الحركة
        }
    }
    return true;
}

// معالجة حركة المشي مع النزول والصعود التلقائي على المنحدر (منخفض جواد)
void Camera::handleKeyboard(bool keys[256], float groundHeight) {
    // 1. التحقق أولاً من أزرار كاميرات المراقبة (0-9)
    handleViewPresets(keys);

    // 2. إذا كنا في وضع المراقبة (1-9): نوقف المشي والجاذبية والتصادم (الماوس فقط)
    if (inPresetView) {
        return;
    }

    // 3. تحديد السرعة الحالية: إذا كان زر Shift مضغوطاً نستخدم sprintSpeed
    float currentSpeed = keys[VK_SHIFT] ? sprintSpeed : speed;

    float nextX = x;
    float nextZ = z;
    float nextY = y;

    float forwardX = sinf(yaw);
    float forwardZ = -cosf(yaw);
    float rightX = cosf(yaw);
    float rightZ = sinf(yaw);

    // حركة للأمام والخلف
    if (keys['W'] || keys[VK_UP]) {
        nextX += forwardX * currentSpeed;
        nextZ += forwardZ * currentSpeed;
    }
    if (keys['S'] || keys[VK_DOWN]) {
        nextX -= forwardX * currentSpeed;
        nextZ -= forwardZ * currentSpeed;
    }

    // حركة لليسار واليمين
    if (keys['A'] || keys[VK_LEFT]) {
        nextX -= rightX * currentSpeed;
        nextZ -= rightZ * currentSpeed;
    }
    if (keys['D'] || keys[VK_RIGHT]) {
        nextX += rightX * currentSpeed;
        nextZ += rightZ * currentSpeed;
    }

    // تعديل ارتفاع الطفو فوق الأرض بالزرين E و Q (يبقى محفوظاً بعد ترك الزر)
    if (keys['E'] && eyeHeight < 80.0f) {
        eyeHeight += 0.25f;
    }
    if (keys['Q'] && eyeHeight > 2.0f) {
        eyeHeight -= 0.25f;
    }

    // تطبيق تتبع الأرضية تلقائياً على الارتفاع الجديد (eyeHeight)
    // حتى لو كنت مرتفعاً، ستنخفض الكاميرا وترتفع بسلاسة مع تضاريس الأرض ومنحدر جواد
    float targetY = groundHeight + eyeHeight;
    nextY = y + (targetY - y) * 0.15f;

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

        if (pitch > 1.4f)  pitch = 1.4f;
        if (pitch < -1.4f) pitch = -1.4f;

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