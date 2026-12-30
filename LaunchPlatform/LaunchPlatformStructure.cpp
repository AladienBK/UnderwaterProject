#include "LaunchPlatformStructure.h"
#include "LaunchPlatformCommon.h"
#include <cmath>

using namespace LPCommon;

namespace LPStructure {

    // --- 1. هيكل المنصة المعدنية الكبيرة (106 × 106) والأعمدة والمنحدر ---
    void drawPlatformStructure(GLUquadric* quadric, int texMetal, int texHazard, int texCrate) {
        // السطح الرئيسي المرفوع (Y = 14 إلى Y = 17)
        bindTex(texMetal);
        glColor3f(0.55f, 0.60f, 0.65f);
        glPushMatrix();
        glTranslatef(0.0f, 15.5f, 0.0f);
        drawBox(106.0f, 3.0f, 106.0f, 12.0f, 12.0f);
        glPopMatrix();

        // إطار تحذيري أصفر/أسود حول حواف المنصة
        bindTex(texHazard);
        glColor3f(0.90f, 0.72f, 0.12f);
        float edgeOffsets[4][3] = {
            { 0.0f, 15.5f,  53.35f },
            { 0.0f, 15.5f, -53.35f },
            { -53.35f, 15.5f,  0.0f },
            { 53.35f, 15.5f,  0.0f }
        };
        for (int i = 0; i < 4; i++) {
            glPushMatrix();
            glTranslatef(edgeOffsets[i][0], edgeOffsets[i][1], edgeOffsets[i][2]);
            if (i < 2) drawBox(106.8f, 2.2f, 0.7f, 20.0f, 1.0f);
            else       drawBox(0.7f, 2.2f, 106.8f, 20.0f, 1.0f);
            glPopMatrix();
        }

        // الأعمدة الأربعة الضخمة الداعمة عند الزوايا (±44, ±44)
        float pillarPos[4][2] = {
            { -44.0f,  44.0f },{ 44.0f,  44.0f },
            { -44.0f, -44.0f },{ 44.0f, -44.0f }
        };
        for (int i = 0; i < 4; i++) {
            glPushMatrix();
            glTranslatef(pillarPos[i][0], 0.0f, pillarPos[i][1]);

            bindTex(texCrate);
            glColor3f(0.32f, 0.35f, 0.38f);
            glPushMatrix();
            glTranslatef(0.0f, 1.25f, 0.0f);
            drawBox(9.0f, 2.5f, 9.0f, 2.0f, 1.0f);
            glPopMatrix();

            bindTex(texMetal);
            glColor3f(0.45f, 0.50f, 0.55f);
            drawCylinderY(quadric, 3.4f, 3.0f, 14.2f, 24);

            glColor3f(0.28f, 0.32f, 0.36f);
            glTranslatef(0.0f, 12.8f, 0.0f);
            drawBox(8.2f, 2.4f, 8.2f, 2.0f, 1.0f);
            glPopMatrix();
        }

        // قاعدة إطلاق الصاروخ ومصدّ اللهب في المركز
        glDisable(GL_TEXTURE_2D);
        glPushMatrix();
        glTranslatef(0.0f, 17.02f, 0.0f);
        glColor3f(0.22f, 0.24f, 0.27f);
        drawCylinderY(quadric, 14.5f, 12.8f, 1.0f, 32);

        glColor3f(0.88f, 0.68f, 0.10f);
        glPushMatrix();
        glTranslatef(0.0f, 1.02f, 0.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluDisk(quadric, 9.0f, 11.8f, 32, 1);
        glPopMatrix();

        glColor3f(0.08f, 0.09f, 0.11f);
        glTranslatef(0.0f, 1.04f, 0.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluDisk(quadric, 0.0f, 9.0f, 28, 1);
        glPopMatrix();

        // الدرابزين المرفوع المحيط بالمنصة (ارتفاع أعلى للحماية من السقوط)
        glColor3f(0.85f, 0.65f, 0.10f);
        // العارضة العلوية عند Y=21.8 والوسطى عند Y=19.6
        glPushMatrix(); glTranslatef(0.0f, 21.8f, -52.2f); drawBox(104.4f, 0.40f, 0.40f); glPopMatrix();
        glPushMatrix(); glTranslatef(0.0f, 19.6f, -52.2f); drawBox(104.4f, 0.30f, 0.30f); glPopMatrix();
        glPushMatrix(); glTranslatef(-52.2f, 21.8f, 0.0f); drawBox(0.40f, 0.40f, 104.4f); glPopMatrix();
        glPushMatrix(); glTranslatef(-52.2f, 19.6f, 0.0f); drawBox(0.30f, 0.30f, 104.4f); glPopMatrix();
        glPushMatrix(); glTranslatef(52.2f, 21.8f, 0.0f);  drawBox(0.40f, 0.40f, 104.4f); glPopMatrix();
        glPushMatrix(); glTranslatef(52.2f, 19.6f, 0.0f);  drawBox(0.30f, 0.30f, 104.4f); glPopMatrix();

        // الضلع الأمامي (+Z) حول فتحة المنحدر
        glPushMatrix(); glTranslatef(-29.35f, 21.8f, 52.2f); drawBox(45.7f, 0.40f, 0.40f); glPopMatrix();
        glPushMatrix(); glTranslatef(-29.35f, 19.6f, 52.2f); drawBox(45.7f, 0.30f, 0.30f); glPopMatrix();
        glPushMatrix(); glTranslatef(29.35f, 21.8f, 52.2f);  drawBox(45.7f, 0.40f, 0.40f); glPopMatrix();
        glPushMatrix(); glTranslatef(29.35f, 19.6f, 52.2f);  drawBox(45.7f, 0.30f, 0.30f); glPopMatrix();

        // القوائم العمودية المرفوعة (ارتفاع 4.8)
        for (float p = -52.2f; p <= 52.3f; p += 10.44f) {
            glPushMatrix(); glTranslatef(p, 19.4f, -52.2f); drawBox(0.40f, 4.8f, 0.40f); glPopMatrix();
            glPushMatrix(); glTranslatef(-52.2f, 19.4f, p); drawBox(0.40f, 4.8f, 0.40f); glPopMatrix();
            glPushMatrix(); glTranslatef(52.2f, 19.4f, p);  drawBox(0.40f, 4.8f, 0.40f); glPopMatrix();
            if (fabs(p) > 6.8f) {
                glPushMatrix(); glTranslatef(p, 19.4f, 52.2f); drawBox(0.40f, 4.8f, 0.40f); glPopMatrix();
            }
        }

        // المنحدر العريض مع حواف أمان جانبية مرفوعة
        bindTex(texMetal);
        glColor3f(0.48f, 0.54f, 0.60f);
        glPushMatrix();
        glTranslatef(0.0f, 8.5f, 63.0f);
        glRotatef(40.36f, 1.0f, 0.0f, 0.0f);
        drawBox(12.0f, 0.8f, 26.25f, 3.0f, 8.0f);

        glDisable(GL_TEXTURE_2D);
        glColor3f(0.85f, 0.65f, 0.10f);
        glPushMatrix(); glTranslatef(-5.8f, 2.0f, 0.0f); drawBox(0.45f, 3.4f, 26.25f); glPopMatrix();
        glPushMatrix(); glTranslatef(5.8f, 2.0f, 0.0f);  drawBox(0.45f, 3.4f, 26.25f); glPopMatrix();
        glPopMatrix();
    }

    // --- 2. برج الإطلاق عند (-28, 17..73, 0) ---
    void drawLaunchTowerBase(int texMetal) {
        glPushMatrix();
        glTranslatef(-28.0f, 17.0f, 0.0f);

        bindTex(texMetal);
        glColor3f(0.75f, 0.25f, 0.18f);
        float cx[4] = { -4.5f,  4.5f, -4.5f,  4.5f };
        float cz[4] = { -4.5f, -4.5f,  4.5f,  4.5f };
        for (int i = 0; i < 4; i++) {
            glPushMatrix();
            glTranslatef(cx[i], 28.0f, cz[i]);
            drawBox(1.1f, 56.0f, 1.1f, 1.0f, 12.0f);
            glPopMatrix();
        }

        glColor3f(0.60f, 0.62f, 0.65f);
        for (float h = 8.0f; h <= 56.0f; h += 8.0f) {
            glPushMatrix();
            glTranslatef(0.0f, h, 0.0f);
            drawBox(10.2f, 0.7f, 10.2f, 3.0f, 3.0f);
            glPopMatrix();
        }

        glDisable(GL_TEXTURE_2D);
        glColor3f(0.78f, 0.30f, 0.22f);
        for (float h = 4.0f; h < 54.0f; h += 8.0f) {
            for (int side = -1; side <= 1; side += 2) {
                glPushMatrix();
                glTranslatef(0.0f, h, side * 4.5f);
                glRotatef(42.0f, 0.0f, 0.0f, 1.0f);
                drawBox(11.8f, 0.45f, 0.45f);
                glPopMatrix();
                glPushMatrix();
                glTranslatef(0.0f, h, side * 4.5f);
                glRotatef(-42.0f, 0.0f, 0.0f, 1.0f);
                drawBox(11.8f, 0.45f, 0.45f);
                glPopMatrix();
            }
        }
        glPopMatrix();
    }

    // --- 3. كابينة التحكم البحرية يمين المنصة ---
    void drawControlCabinSolid(GLUquadric* quadric, int texMetal, int texCrate) {
        glPushMatrix();
        glTranslatef(64.0f, 0.0f, 0.0f);

        bindTex(texMetal);
        glColor3f(0.36f, 0.40f, 0.45f);
        glPushMatrix(); glTranslatef(0.0f, 0.35f, 0.0f); drawBox(18.0f, 0.7f, 24.0f, 4.0f, 4.0f); glPopMatrix();
        glPushMatrix(); glTranslatef(0.0f, 11.65f, 0.0f); drawBox(18.8f, 0.8f, 24.8f, 4.0f, 4.0f); glPopMatrix();

        bindTex(texCrate);
        glColor3f(0.52f, 0.58f, 0.62f);
        glPushMatrix(); glTranslatef(8.6f, 6.0f, 0.0f); drawBox(0.8f, 11.2f, 24.0f, 4.0f, 2.0f); glPopMatrix();

        for (int s = -1; s <= 1; s += 2) {
            glPushMatrix(); glTranslatef(0.0f, 2.0f, s * 11.6f); drawBox(18.0f, 4.0f, 0.8f, 3.0f, 1.0f); glPopMatrix();
            glPushMatrix(); glTranslatef(0.0f, 10.5f, s * 11.6f); drawBox(18.0f, 2.2f, 0.8f, 3.0f, 1.0f); glPopMatrix();
            glPushMatrix(); glTranslatef(-7.8f, 6.7f, s * 11.6f); drawBox(2.4f, 5.5f, 0.8f); glPopMatrix();
            glPushMatrix(); glTranslatef(7.8f, 6.7f, s * 11.6f); drawBox(2.4f, 5.5f, 0.8f); glPopMatrix();
        }

        glPushMatrix(); glTranslatef(-8.6f, 6.0f, -8.0f); drawBox(0.8f, 11.2f, 8.0f, 2.0f, 2.0f); glPopMatrix();
        glPushMatrix(); glTranslatef(-8.6f, 6.0f, 8.0f); drawBox(0.8f, 11.2f, 8.0f, 2.0f, 2.0f); glPopMatrix();
        glPushMatrix(); glTranslatef(-8.6f, 10.3f, 0.0f); drawBox(0.8f, 2.6f, 8.0f, 2.0f, 1.0f); glPopMatrix();

        glDisable(GL_TEXTURE_2D);
        glColor3f(0.25f, 0.28f, 0.32f);
        glPushMatrix(); glTranslatef(4.8f, 1.9f, 0.0f); drawBox(3.8f, 3.2f, 13.0f); glPopMatrix();

        glColor3f(0.18f, 0.20f, 0.24f);
        glPushMatrix();
        glTranslatef(3.2f, 3.7f, 0.0f);
        glRotatef(20.0f, 0.0f, 0.0f, 1.0f);
        drawBox(2.0f, 0.35f, 12.0f);
        glPopMatrix();

        setEmissive(0.85f, 0.1f, 0.1f);
        glColor3f(1.0f, 0.15f, 0.15f);
        glPushMatrix(); glTranslatef(3.1f, 4.0f, -2.0f); drawCylinderY(quadric, 0.38f, 0.38f, 0.25f, 12); glPopMatrix();

        setEmissive(0.1f, 0.85f, 0.2f);
        glColor3f(0.15f, 1.0f, 0.25f);
        glPushMatrix(); glTranslatef(3.1f, 4.0f, 2.0f); drawCylinderY(quadric, 0.38f, 0.38f, 0.25f, 12); glPopMatrix();

        setEmissive(0.05f, 0.45f, 0.55f);
        glColor3f(0.10f, 0.85f, 0.95f);
        for (int m = -1; m <= 1; m++) {
            glPushMatrix();
            glTranslatef(5.8f, 5.8f, m * 4.2f);
            drawBox(0.35f, 2.8f, 3.4f);
            glPopMatrix();
        }
        resetEmissive();

        setEmissive(0.65f, 0.75f, 0.85f);
        glColor3f(0.9f, 0.95f, 1.0f);
        glPushMatrix(); glTranslatef(0.0f, 11.1f, 0.0f); drawBox(5.0f, 0.3f, 8.0f); glPopMatrix();
        resetEmissive();
        glPopMatrix();
    }

    // --- 4. محطة معدات الغوص يسار المنصة ---
    void drawDivingStation(GLUquadric* quadric, int texMetal, int texCrate) {
        glPushMatrix();
        glTranslatef(-64.0f, 0.0f, 0.0f);

        bindTex(texMetal);
        glColor3f(0.38f, 0.42f, 0.46f);
        glPushMatrix(); glTranslatef(0.0f, 0.45f, 0.0f); drawBox(18.0f, 0.9f, 24.0f, 3.0f, 4.0f); glPopMatrix();

        glDisable(GL_TEXTURE_2D);
        glColor3f(0.30f, 0.33f, 0.36f);
        glPushMatrix(); glTranslatef(-3.5f, 3.2f, -6.5f); drawBox(7.8f, 0.4f, 3.6f); glPopMatrix();

        for (int i = 0; i < 8; i++) {
            float tx = -6.2f + (i % 4) * 1.85f;
            float tz = -7.5f + (i / 4) * 2.0f;
            glPushMatrix();
            glTranslatef(tx, 0.9f, tz);
            glColor3f(0.95f, 0.78f, 0.08f);
            drawCylinderY(quadric, 0.72f, 0.72f, 4.4f, 16);
            glTranslatef(0.0f, 4.4f, 0.0f);
            gluSphere(quadric, 0.72f, 14, 12);
            glColor3f(0.75f, 0.78f, 0.82f);
            glTranslatef(0.0f, 0.72f, 0.0f);
            drawCylinderY(quadric, 0.22f, 0.22f, 0.55f, 10);
            glPopMatrix();
        }

        bindTex(texCrate);
        glColor3f(0.70f, 0.55f, 0.35f);
        glPushMatrix(); glTranslatef(4.2f, 2.7f, -5.5f); drawBox(4.5f, 3.6f, 4.5f, 1.0f, 1.0f); glPopMatrix();
        glPushMatrix(); glTranslatef(4.6f, 2.3f, 2.5f); drawBox(3.8f, 2.8f, 3.8f, 1.0f, 1.0f); glPopMatrix();
        glPushMatrix(); glTranslatef(4.2f, 5.8f, -5.5f); drawBox(3.0f, 2.4f, 3.0f, 1.0f, 1.0f); glPopMatrix();

        glDisable(GL_TEXTURE_2D);
        glColor3f(0.85f, 0.45f, 0.10f);
        glPushMatrix();
        glTranslatef(-2.8f, 0.9f, 5.2f);
        glPushMatrix(); glTranslatef(0.0f, 0.2f, 0.0f); drawBox(6.4f, 0.4f, 6.4f); glPopMatrix();
        glPushMatrix(); glTranslatef(0.0f, 7.6f, 0.0f); drawBox(6.4f, 0.4f, 6.4f); glPopMatrix();
        for (int sx = -1; sx <= 1; sx += 2) {
            for (int sz = -1; sz <= 1; sz += 2) {
                glPushMatrix();
                glTranslatef(sx * 3.0f, 3.9f, sz * 3.0f);
                drawBox(0.35f, 7.2f, 0.35f);
                glPopMatrix();
            }
        }
        glPopMatrix();
        glPopMatrix();
    }

    // --- 5. أربعة أبراج إنارة مستقلة على الزوايا الأربع ---
    void drawSpotlightTowers(GLUquadric* quadric, int texMetal, int texCrate) {
        for (int i = 0; i < 4; i++) {
            float lx = LP_LIGHT_TOWERS[i][0];
            float lz = LP_LIGHT_TOWERS[i][1];
            float yaw = atan2f(-lx, -lz) * (180.0f / LP_PI);

            glPushMatrix();
            glTranslatef(lx, 0.0f, lz);

            bindTex(texCrate);
            glColor3f(0.30f, 0.34f, 0.38f);
            glPushMatrix(); glTranslatef(0.0f, 1.4f, 0.0f); drawBox(6.5f, 2.8f, 6.5f, 2.0f, 1.0f); glPopMatrix();

            bindTex(texMetal);
            glColor3f(0.48f, 0.53f, 0.58f);
            drawCylinderY(quadric, 1.65f, 0.95f, 46.0f, 18);

            glDisable(GL_TEXTURE_2D);
            glColor3f(0.85f, 0.65f, 0.12f);
            for (float h = 12.0f; h <= 36.0f; h += 12.0f) {
                glPushMatrix();
                glTranslatef(0.0f, h, 0.0f);
                drawCylinderY(quadric, 1.60f, 1.60f, 0.9f, 16);
                glPopMatrix();
            }

            glTranslatef(0.0f, 46.0f, 0.0f);
            glRotatef(yaw, 0.0f, 1.0f, 0.0f);
            glRotatef(6.0f, 1.0f, 0.0f, 0.0f); // توجيه نحو منتصف الصاروخ وليس نحو الأرضية

            glColor3f(0.18f, 0.20f, 0.24f);
            drawBox(5.6f, 3.4f, 3.6f);

            setEmissive(1.0f, 0.96f, 0.78f);
            glColor3f(1.0f, 0.98f, 0.85f);
            glPushMatrix(); glTranslatef(-1.35f, 0.0f, 1.85f); gluDisk(quadric, 0.0f, 1.15f, 18, 1); glPopMatrix();
            glPushMatrix(); glTranslatef(1.35f, 0.0f, 1.85f); gluDisk(quadric, 0.0f, 1.15f, 18, 1); glPopMatrix();
            resetEmissive();
            glPopMatrix();
        }
    }

}