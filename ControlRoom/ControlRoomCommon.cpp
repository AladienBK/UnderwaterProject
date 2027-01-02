#include "ControlRoomCommon.h"
#include <cmath>

namespace CR {
    static double timerFrequency() {
        LARGE_INTEGER frequency = {};
        return QueryPerformanceFrequency(&frequency) ? double(frequency.QuadPart) : 0.0;
    }

    double clockSeconds() {
        static const double frequency = timerFrequency();
        if (frequency == 0)
            return double(GetTickCount64()) / 1000.0;
        LARGE_INTEGER counter = {};
        QueryPerformanceCounter(&counter);
        return double(counter.QuadPart) / frequency;
    }

    // باقي القسمة يعيد الزمن إلى بداية الدورة بعد انتهائها، دون تغيير سرعة الجهاز.
    float animationCycle(double elapsedSeconds, float period) {
        return float(std::fmod(elapsedSeconds, double(period)));
    }

    // مخطط الغرفة الثمانية
    const PointXZ roomPlan[8] = {
        { -26, 24 },{ 26, 24 },{ 32, 18 },{ 32, -18 },
        { 26, -24 },{ -26, -24 },{ -32, -18 },{ -32, 18 }
    };

    // مواقع المصابيح الأمامية
    const Lamp frontLamps[4] = {
        { -17.5f, 13, 24 },{ 17.5f, 13, 24 },
        { -8.5f, 9.5f, 40 },{ 8.5f, 9.5f, 40 }
    };

    const float ceilingRows[2] = { -9.0f, 9.0f };

    ModelPosition cameraInModel(const Camera& cam) {
        return {
            (cam.getX() - modelX) / stationScale,
            cam.getY() / stationScale,
            (cam.getZ() - modelZ) / stationScale
        };
    }

    void metal() { glColor3f(0.66f, 0.76f, 0.80f); } // معدن فاتح
    void steel() { glColor3f(0.24f, 0.36f, 0.43f); } // فولاذ داكن
    void trim() { glColor3f(0.90f, 0.55f, 0.16f); } // برتقالي للتحذير والزخرفة

    // رسم منشور هندسي اعتماداً على نقاط قاعدته مع حساب إحداثيات الخامات (UV) والنورمال
    void drawPrism(const PointXZ points[], int count, float bottom, float top) {
        glBegin(GL_POLYGON);
        glNormal3f(0, 1, 0);
        for (int i = 0; i < count; ++i) {
            glTexCoord2f(points[i].x / tileSize, -points[i].z / tileSize);
            glVertex3f(points[i].x, top, points[i].z);
        }
        glEnd();

        glBegin(GL_POLYGON);
        glNormal3f(0, -1, 0);
        for (int i = count - 1; i >= 0; --i) {
            glTexCoord2f(points[i].x / tileSize, points[i].z / tileSize);
            glVertex3f(points[i].x, bottom, points[i].z);
        }
        glEnd();

        glBegin(GL_QUADS);
        for (int i = 0; i < count; ++i) {
            PointXZ a = points[i];
            PointXZ b = points[(i + 1) % count];
            float dx = b.x - a.x;
            float dz = b.z - a.z;
            float length = std::sqrt(dx * dx + dz * dz);
            glNormal3f(-dz / length, 0, dx / length);
            float u1 = (a.x * dx + a.z * dz) / (length * tileSize);
            float u2 = u1 + length / tileSize;
            float v1 = bottom / tileSize, v2 = top / tileSize;
            glTexCoord2f(u1, v1);
            glVertex3f(a.x, bottom, a.z);
            glTexCoord2f(u2, v1);
            glVertex3f(b.x, bottom, b.z);
            glTexCoord2f(u2, v2);
            glVertex3f(b.x, top, b.z);
            glTexCoord2f(u1, v2);
            glVertex3f(a.x, top, a.z);
        }
        glEnd();
    }

    // رسم صندوق (متوازي مستطيلات) باستخدام drawPrism
    void drawBox(float x1, float x2, float y1, float y2, float z1, float z2) {
        const PointXZ base[] = { { x1, z2 },{ x2, z2 },{ x2, z1 },{ x1, z1 } };
        drawPrism(base, 4, y1, y2);
    }

    // رسم أنبوب أسطواني مغلق الطرفين على أي محور (X أو Y أو Z)
    void tube(GLUquadric* q, char axis, float x, float y, float z, float radius, float length) {
        glPushMatrix();
        glTranslatef(x, y, z);
        if (axis == 'X') glRotatef(90, 0, 1, 0);
        if (axis == 'Y') glRotatef(-90, 1, 0, 0);
        if (length > tileSize) {
            glMatrixMode(GL_TEXTURE);
            glPushMatrix();
            glScalef(1, length / tileSize, 1);
            glMatrixMode(GL_MODELVIEW);
        }
        gluCylinder(q, radius, radius, length, 20, 1);
        if (length > tileSize) {
            glMatrixMode(GL_TEXTURE);
            glPopMatrix();
            glMatrixMode(GL_MODELVIEW);
        }
        glPushMatrix();
        glRotatef(180, 1, 0, 0);
        gluDisk(q, 0, radius, 20, 1);
        glPopMatrix();
        glTranslatef(0, 0, length);
        gluDisk(q, 0, radius, 20, 1);
        glPopMatrix();
    }

    // نغيّر الارتفاع فقط، ونترك لون الشقوق وخامتها للدالة المستدعية.
    void horizontalSlots(float left, float right, float bottom, float spacing,
        float height, float back, float front, int count) {
        for (int i = 0; i < count; ++i) {
            float y = bottom + i * spacing;
            drawBox(left, right, y, y + height, back, front);
        }
    }

    // رسم وصلة كروية بين الأنابيب
    void joint(GLUquadric* q, float x, float y, float z, float radius) {
        glPushMatrix();
        glTranslatef(x, y, z);
        gluSphere(q, radius, 20, 12);
        glPopMatrix();
    }

    // بدء وضع الانبعاث الذاتي (للأجسام المضيئة كالشاشات والمصابيح)
    void beginEmission() {
        glPushAttrib(GL_CURRENT_BIT | GL_LIGHTING_BIT | GL_ENABLE_BIT);
        glDisable(GL_TEXTURE_2D);
        glEnable(GL_LIGHTING);
        glDisable(GL_COLOR_MATERIAL);
        const GLfloat black[] = { 0, 0, 0, 1 };
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, black);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, black);
        glColorMaterial(GL_FRONT_AND_BACK, GL_EMISSION);
        glEnable(GL_COLOR_MATERIAL);
    }

    void endEmission() {
        glPopAttrib();
    }
}
