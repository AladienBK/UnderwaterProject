#include "LaunchPlatformRocket.h"
#include <cmath>

using namespace LPCommon;

namespace LPRocket {

    void drawAnimatedTowerParts(GLUquadric* quadric, float radarAngle, float beaconAngle,
        float clampArmAngle, bool rocketLaunched, bool rocketFinished) {
        glDisable(GL_TEXTURE_2D);

        // 1. الرادار الدوّار أعلى البرج
        glPushMatrix();
        glTranslatef(-28.0f, 73.5f, 0.0f);
        glRotatef(radarAngle, 0.0f, 1.0f, 0.0f);

        glColor3f(0.75f, 0.78f, 0.82f);
        drawCylinderY(quadric, 0.55f, 0.55f, 4.5f, 14);

        glTranslatef(0.0f, 3.8f, 0.0f);
        glRotatef(25.0f, 0.0f, 0.0f, 1.0f);
        drawBox(0.5f, 4.8f, 8.2f);
        glPopMatrix();

        // 2. ذراع التثبيت التي تفتح للخلف عند الإطلاق
        glPushMatrix();
        glTranslatef(-23.5f, 40.0f, 0.0f);
        glRotatef(clampArmAngle, 0.0f, 0.0f, 1.0f);

        glColor3f(0.90f, 0.68f, 0.12f);
        glPushMatrix(); glTranslatef(9.5f, 0.0f, 0.0f); drawBox(19.0f, 1.4f, 2.0f); glPopMatrix();

        glColor3f(0.30f, 0.32f, 0.35f);
        glPushMatrix(); glTranslatef(19.0f, 0.0f, 0.0f); drawBox(2.0f, 2.8f, 7.6f); glPopMatrix();
        glPopMatrix();

        // 3. مصابيح تحذير دوّارة على زوايا المنصة
        float corners[4][2] = {
            { -51.5f,  51.5f },{ 51.5f,  51.5f },
            { -51.5f, -51.5f },{ 51.5f, -51.5f }
        };
        bool flashOn = (sinf(beaconAngle * LP_PI / 180.0f) > 0.0f);

        for (int i = 0; i < 4; i++) {
            glPushMatrix();
            glTranslatef(corners[i][0], 20.3f, corners[i][1]);
            glRotatef(beaconAngle, 0.0f, 1.0f, 0.0f);

            glColor3f(0.22f, 0.24f, 0.26f);
            drawCylinderY(quadric, 0.85f, 0.70f, 0.9f, 12);

            glTranslatef(0.0f, 1.35f, 0.0f);
            if (rocketLaunched && !rocketFinished) {
                if (flashOn) setEmissive(1.0f, 0.1f, 0.05f);
                glColor3f(1.0f, 0.15f, 0.10f);
            }
            else {
                if (flashOn) setEmissive(0.9f, 0.55f, 0.05f);
                glColor3f(1.0f, 0.65f, 0.10f);
            }
            gluSphere(quadric, 0.80f, 12, 10);
            resetEmissive();
            glPopMatrix();
        }
    }

    void drawRocket(GLUquadric* quadric, int texRocket, float rocketX, float rocketY,
        float rocketTiltZ, bool rocketFinished) {
        if (rocketFinished) return;

        glPushMatrix();
        glTranslatef(rocketX, rocketY, 0.0f);
        glRotatef(rocketTiltZ, 0.0f, 0.0f, 1.0f);

        // فوهة المحرك
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.22f, 0.24f, 0.28f);
        drawCylinderY(quadric, 3.4f, 2.2f, 3.5f, 24);

        // جسم الصاروخ الرئيسي
        bindTex(texRocket);
        glColor3f(0.92f, 0.94f, 0.96f);
        glPushMatrix();
        glTranslatef(0.0f, 3.5f, 0.0f);
        drawCylinderY(quadric, 4.2f, 4.2f, 27.0f, 28);
        glPopMatrix();

        // أشرطة زخرفية
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.85f, 0.15f, 0.12f);
        glPushMatrix(); glTranslatef(0.0f, 23.0f, 0.0f); drawCylinderY(quadric, 4.32f, 4.32f, 3.2f, 28); glPopMatrix();

        glColor3f(0.24f, 0.28f, 0.34f);
        glPushMatrix(); glTranslatef(0.0f, 5.5f, 0.0f); drawCylinderY(quadric, 4.30f, 4.30f, 1.8f, 28); glPopMatrix();

        // نافذة دائرية مضيئة
        setEmissive(0.1f, 0.45f, 0.55f);
        glColor3f(0.2f, 0.85f, 0.98f);
        glPushMatrix(); glTranslatef(0.0f, 18.5f, 4.05f); gluSphere(quadric, 1.25f, 16, 14); glPopMatrix();
        resetEmissive();

        // رأس الصاروخ المخروطي
        glColor3f(0.88f, 0.16f, 0.12f);
        glPushMatrix(); glTranslatef(0.0f, 30.5f, 0.0f); drawCylinderY(quadric, 4.2f, 0.0f, 11.5f, 28); glPopMatrix();

        // الزعانف الأربعة (مغلقة بالكامل من الأمام والخلف والأسفل والجانب المائل)
        glColor3f(0.82f, 0.18f, 0.14f);
        for (int i = 0; i < 4; i++) {
            glPushMatrix();
            glRotatef(i * 90.0f, 0.0f, 1.0f, 0.0f);

            // الوجهان الأمامي والخلفي (مثلثات)
            glBegin(GL_TRIANGLES);
            // الوجه الأمامي (+Z)
            glNormal3f(0.0f, 0.0f, 1.0f);
            glVertex3f(4.10f, 4.0f, 0.30f);
            glVertex3f(9.20f, 1.2f, 0.30f);
            glVertex3f(4.10f, 14.5f, 0.30f);

            // الوجه الخلفي (-Z)
            glNormal3f(0.0f, 0.0f, -1.0f);
            glVertex3f(4.10f, 4.0f, -0.30f);
            glVertex3f(4.10f, 14.5f, -0.30f);
            glVertex3f(9.20f, 1.2f, -0.30f);
            glEnd();

            // إغلاق الحواف الفارغة (مستطيلات رباعية بين الوجهين)
            glBegin(GL_QUADS);
            // الحافة المائلة الخارجية (الربط بين القمة والطرف السفلي)
            glNormal3f(0.9f, 0.4f, 0.0f);
            glVertex3f(4.10f, 14.5f, 0.30f);
            glVertex3f(9.20f, 1.2f, 0.30f);
            glVertex3f(9.20f, 1.2f, -0.30f);
            glVertex3f(4.10f, 14.5f, -0.30f);

            // الحافة السفلية للزعنفة
            glNormal3f(-0.45f, -0.9f, 0.0f);
            glVertex3f(4.10f, 4.0f, -0.30f);
            glVertex3f(9.20f, 1.2f, -0.30f);
            glVertex3f(9.20f, 1.2f, 0.30f);
            glVertex3f(4.10f, 4.0f, 0.30f);
            glEnd();

            glPopMatrix();
        }
        glPopMatrix();
    }

    void drawTransparentParts(GLUquadric* quadric, float rocketX, float rocketY, float rocketTiltZ,
        float flamePulse, bool rocketLaunched, bool rocketFinished,
        const RocketParticle particles[], int maxParticles) {
        glDisable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);

        // 1. نوافذ كابينة التحكم الزجاجية
        glColor4f(0.45f, 0.85f, 0.95f, 0.32f);
        glPushMatrix();
        glTranslatef(64.0f, 6.7f, 0.0f);
        glPushMatrix(); glTranslatef(0.0f, 0.0f, -11.6f); drawBox(13.2f, 5.4f, 0.2f); glPopMatrix();
        glPushMatrix(); glTranslatef(0.0f, 0.0f, 11.6f); drawBox(13.2f, 5.4f, 0.2f); glPopMatrix();
        glPopMatrix();

        // 2. أربعة مخاريط ضوئية موجهة بدقة نحو منتصف الصاروخ ولا تخترق الأرضية أو الطرف الثاني
        glDisable(GL_LIGHTING);
        for (int i = 0; i < 4; i++) {
            float lx = LP_LIGHT_TOWERS[i][0];
            float lz = LP_LIGHT_TOWERS[i][1];

            // الهدف: منتصف جسم الصاروخ (أعلى بكثير من سطح المنصة Y=17)
            float targetX = 0.0f;
            float targetY = 38.0f;
            float targetZ = 0.0f;

            float dx = targetX - lx;
            float dy = targetY - 46.0f;
            float dz = targetZ - lz;

            // حساب المسافة الدقيقة بين البرج والصاروخ (لإيقاف الشعاع عند الصاروخ تماماً)
            float dist = sqrtf(dx * dx + dy * dy + dz * dz);
            float horizDist = sqrtf(dx * dx + dz * dz);

            // زوايا التوجيه الدقيقة (Yaw أفقي + Pitch عمودي)
            float yaw = atan2f(dx, dz) * (180.0f / LP_PI);
            float pitch = -atan2f(dy, horizDist) * (180.0f / LP_PI);

            glPushMatrix();
            glTranslatef(lx, 46.0f, lz);
            glRotatef(yaw, 0.0f, 1.0f, 0.0f);
            glRotatef(pitch, 1.0f, 0.0f, 0.0f);
            glTranslatef(0.0f, 0.0f, 1.85f); // يبدأ من عدسة الكاشف

            // شفافية ناعمة وشكل مخروطي أنيق ينتهي قبل مركز الصاروخ بقليل
            glColor4f(1.0f, 0.98f, 0.80f, 0.09f);
            gluCylinder(quadric, 1.3f, 7.5f, dist - 5.5f, 20, 2);
            glPopMatrix();
        }
        glEnable(GL_LIGHTING);

        // 3. اللهب والفقاعات
        if (rocketLaunched && !rocketFinished) {
            float pulse = 0.85f + 0.25f * sinf(flamePulse * 3.0f);
            glPushMatrix();
            glTranslatef(rocketX, rocketY, 0.0f);
            glRotatef(rocketTiltZ, 0.0f, 0.0f, 1.0f);

            setEmissive(1.0f, 0.45f, 0.05f);
            glColor4f(1.0f, 0.45f, 0.05f, 0.65f);
            glPushMatrix(); glRotatef(90.0f, 1.0f, 0.0f, 0.0f); gluCylinder(quadric, 3.1f, 0.0f, 15.0f * pulse, 18, 2); glPopMatrix();

            setEmissive(1.0f, 0.95f, 0.35f);
            glColor4f(1.0f, 0.95f, 0.40f, 0.85f);
            glPushMatrix(); glRotatef(90.0f, 1.0f, 0.0f, 0.0f); gluCylinder(quadric, 1.75f, 0.0f, 9.0f * pulse, 16, 2); glPopMatrix();
            resetEmissive();
            glPopMatrix();
        }

        for (int i = 0; i < maxParticles; i++) {
            if (particles[i].active) {
                glPushMatrix();
                glTranslatef(particles[i].x, particles[i].y, particles[i].z);
                glColor4f(0.85f, 0.95f, 1.0f, particles[i].life * 0.55f);
                gluSphere(quadric, particles[i].size, 10, 8);
                glPopMatrix();
            }
        }

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

}