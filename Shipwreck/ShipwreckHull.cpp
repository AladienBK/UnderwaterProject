#include "ShipwreckHull.h"
#include "ShipwreckCommon.h"
#include <cmath>

using namespace SWCommon;

namespace SWHull {

    void drawHull(GLUquadric* quad, int rustTex, int metalTex) {
        const float dx = 1.5f, da = 10.0f;
        for (float x = NOSE; x < BREAK - 0.01f; x += dx)
            for (float a = -90; a < 270; a += da) {
                if (isHole(x + dx / 2, a + da / 2)) continue;
                if (x > -7 && x < 7 && a > -55 && a < 15) continue;

                int plate = (int)((x + 50) / 6) * 17 + (int)((a + 90) / 30);
                float tone = 0.75f + 0.35f * hashf(plate);
                float low = (a < -10 || a > 190) ? 0.35f : 0.0f;
                bool seam = fmodf(x + 50, 6.0f) < dx;
                if (seam) tone *= 0.6f;

                float xs[4] = { x, x + dx, x + dx, x };
                float as[4] = { a, a, a + da, a + da };
                for (int layer = 0; layer < 2; layer++) {
                    if (layer == 0)
                        useTexture(rustTex, tone * (1 - low), tone * (1 - low * 0.2f), tone * (1 - low * 0.6f));
                    else
                        useTexture(metalTex, tone * 0.8f, tone * 0.85f, tone * 0.75f);

                    glBegin(GL_QUADS);
                    for (int c = 0; c < 4; c++) {
                        float p[3];
                        hullPoint(xs[c], as[c], layer == 0 ? 0.0f : -0.45f, p);
                        float s = layer == 0 ? 1.0f : -1.0f;
                        glNormal3f(0, s * sinf(as[c] * DEG), s * cosf(as[c] * DEG));
                        glTexCoord2f(xs[c] / 18, as[c] / 70);
                        glVertex3fv(p);
                    }
                    glEnd();
                }
            }

        // الأضلاع الحلقية
        useTexture(rustTex, 0.55f, 0.4f, 0.3f);
        for (float x = -33; x <= BREAK; x += 4.6f)
            for (float a = -60; a < 240; a += 15) {
                if (x > BREAK - 6 && hashf((int)a + 500) > 0.5f) continue;
                float p[3], q[3];
                hullPoint(x, a, -0.7f, p);
                hullPoint(x, a + 15, -0.7f, q);
                beam(quad, p[0], p[1], p[2], q[0], q[1], q[2], 0.32f, 0.32f);
            }

        // عوارض طولية ممزقة عند الكسر
        for (int i = 0; i < 14; i++) {
            float a = -20 + i * 17.0f, p[3];
            hullPoint(BREAK - 5, a, -0.6f, p);
            float L = 4 + 6 * hashf(i + 40);
            beam(quad, p[0], p[1], p[2], p[0] + L, p[1] + 3 * hashf(i + 41) - 2, p[2] + 3 * hashf(i + 42) - 1.5f, 0.3f, 0.1f);
        }

        // صفائح مقشرة ومنحنية للخارج
        float peel[9][2] = { { -9,72 },{ 3,44 },{ -1,92 },{ 13,128 },{ 21,100 },{ -23,96 },{ 26,58 },{ 10,140 },{ -37,50 } };
        for (int i = 0; i < 9; i++) {
            float p[3];
            hullPoint(peel[i][0], peel[i][1], 0, p);
            useTexture(rustTex, 0.8f, 0.6f, 0.45f);
            glPushMatrix();
            glTranslatef(p[0], p[1], p[2]);
            glRotatef(-peel[i][1], 1, 0, 0);
            glRotatef(25 + 40 * hashf(i), 0, 0, 1);
            box(0, 2 + 2 * hashf(i + 1), -0.1f, 0.1f, -1.2f, 1.2f);
            glPopMatrix();
        }

        // صفوف البراغي
        useTexture(rustTex, 0.45f, 0.35f, 0.28f);
        for (float x = CYL; x < BREAK - 4; x += 12)
            for (float a = -30; a < 210; a += 18) {
                float p[3];
                if (isHole(x + 0.4f, a)) continue;
                hullPoint(x + 0.4f, a, 0.05f, p);
                glPushMatrix();
                glTranslatef(p[0], p[1], p[2]);
                gluSphere(quad, 0.17f, 4, 3);
                glPopMatrix();
            }

        // أطر النوافذ
        useTexture(metalTex, 0.75f, 0.6f, 0.3f);
        for (int i = 0; i < NPORTS; i++)
            for (int side = -1; side <= 1; side += 2) {
                float z = side * sqrtf(RAD * RAD - (PORT_Y - HULL_Y) * (PORT_Y - HULL_Y));
                glPushMatrix();
                glTranslatef(PORTS[i], PORT_Y, z);
                torus(PORT_R + 0.2f, 0.4f);
                glPopMatrix();
            }

        // أنابيب الطوربيد في المقدمة
        useTexture(metalTex, 0.35f, 0.3f, 0.25f);
        for (int i = -1; i <= 1; i += 2) {
            glPushMatrix();
            glTranslatef(NOSE + 1.3f, 6, i * 2.6f);
            glRotatef(90, 0, 1, 0);
            torus(1.3f, 0.35f);
            glPopMatrix();
        }

        // جنيح أمامي سليم وآخر مكسور ساقط
        useTexture(rustTex, 0.7f, 0.55f, 0.4f);
        box(-35, -30, 6.6f, 7.2f, 8, 17);
        glPushMatrix();
        glTranslatef(-30, 0.8f, -20);
        glRotatef(35, 0, 1, 0);
        glRotatef(8, 1, 0, 0);
        box(-2.5f, 2.5f, -0.3f, 0.3f, -4.5f, 4.5f);
        glPopMatrix();
    }

    void drawTower(GLUquadric* quad, int rustTex, int metalTex) {
        glPushMatrix();
        glTranslatef(-13, HULL_Y + RAD - 1, 0);
        glRotatef(-13, 1, 0, 0);
        glRotatef(4, 0, 0, 1);

        for (int i = 0; i < 32; i++)
            for (int j = 0; j < 8; j++) {
                if ((j > 5 && hashf(i * 9 + j) > 0.45f) || hashf(i / 2 * 13 + j / 2) > 0.85f) continue;
                float a = i * 2 * PI / 32, b = (i + 1) * 2 * PI / 32;
                float y0 = j * 1.2f, y1 = y0 + 1.2f;
                float t = 0.7f + 0.4f * hashf(i / 3 * 5 + j / 2);
                useTexture(rustTex, t, t * 0.95f, t * 0.9f);
                glBegin(GL_QUADS);
                glNormal3f(cosf(a), 0, sinf(a));
                glTexCoord2f(i / 8.0f, j / 6.0f);             glVertex3f(8 * cosf(a), y0, 3.8f * sinf(a));
                glTexCoord2f((i + 1) / 8.0f, j / 6.0f);       glVertex3f(8 * cosf(b), y0, 3.8f * sinf(b));
                glTexCoord2f((i + 1) / 8.0f, (j + 1) / 6.0f); glVertex3f(8 * cosf(b), y1, 3.8f * sinf(b));
                glTexCoord2f(i / 8.0f, (j + 1) / 6.0f);       glVertex3f(8 * cosf(a), y1, 3.8f * sinf(a));
                glEnd();
            }

        useTexture(metalTex, 0.55f, 0.5f, 0.45f);
        beam(quad, -2, 4, 0, -2, 17, 0, 0.45f, 0.35f);
        beam(quad, -2, 17, 0, -4.5f, 17.5f, 0.5f, 0.35f, 0.3f);
        beam(quad, 1, 4, 0, 2.5f, 14, 1, 0.3f, 0.25f);

        useTexture(rustTex, 0.6f, 0.4f, 0.3f);
        beam(quad, 4.5f, 3, 0, 5.5f, 13, -0.5f, 1.3f, 1.1f);
        glPushMatrix();
        glTranslatef(5.5f, 13, -0.5f);
        glRotatef(90, 1, 0, 0);
        torus(1.15f, 0.25f);
        glPopMatrix();
        glPopMatrix();

        // درابزين السطح المتكسر
        useTexture(rustTex, 0.55f, 0.45f, 0.35f);
        for (int i = 0; i < 16; i++) {
            float x = -30.0f + i * 3.5f, y = HULL_Y + RAD - 0.3f;
            if (x > -22 && x < -4) continue;
            if (hashf(i + 90) > 0.75f) continue;
            float lean = hashf(i + 91) - 0.5f;
            beam(quad, x, y - dent(x, 90), 2, x + lean, y + 2.4f, 2 + lean, 0.15f, 0.12f);
            if (hashf(i + 92) > 0.4f) beam(quad, x + lean, y + 2.4f, 2 + lean, x + 3.5f, y + 2.0f + lean, 2, 0.12f, 0.12f);
        }

        // أسلاك وكابلات متدلية
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_LIGHTING);
        glColor3f(0.06f, 0.06f, 0.05f);
        glLineWidth(2.0f);
        rope(-16, 34, -3, -44, 14, 0, 3);
        rope(-12, 30, -2, 25, 19, 1, 5);
        for (int i = 0; i < 14; i++) {
            float x = -10 + 36 * hashf(i + 20), z = 8 * hashf(i + 21) - 4;
            rope(x, 18, z, x + 2 * hashf(i + 22), 10 + 5 * hashf(i + 23), z + 1, 0);
        }
        glLineWidth(1.0f);
        glEnable(GL_LIGHTING);
    }

    void drawStern(GLUquadric* quad, int rustTex) {
        glPushMatrix();
        glTranslatef(37, -1.5f, -4);
        glRotatef(16, 0, 1, 0);
        glRotatef(22, 1, 0, 0);
        glRotatef(-5, 0, 0, 1);

        for (int i = 0; i < 24; i++)
            for (int j = 0; j < 36; j++) {
                float x0 = i * 0.75f, x1 = x0 + 0.75f;
                if (x0 < 5 * hashf(j / 2 + 70)) continue;
                if (hashf(i / 3 * 11 + j / 3) > 0.88f) continue;
                float t = 0.65f + 0.45f * hashf(i / 6 * 7 + j / 4);
                useTexture(rustTex, t, t * 0.93f, t * 0.85f);
                glBegin(GL_QUADS);
                for (int c = 0; c < 4; c++) {
                    float x = (c == 1 || c == 2) ? x1 : x0;
                    float a = (j + (c >= 2)) * 2 * PI / 36;
                    float r = RAD - (RAD - 2) * powf(x / 18, 1.6f);
                    glNormal3f(0.3f, sinf(a), cosf(a));
                    glTexCoord2f(x / 18, a);
                    glVertex3f(x, HULL_Y + r * sinf(a), r * cosf(a));
                }
                glEnd();
            }

        useTexture(rustTex, 0.5f, 0.36f, 0.28f);
        for (float x = 3; x < 14; x += 4) {
            float r = RAD - (RAD - 2) * powf(x / 18, 1.6f) - 0.4f;
            glPushMatrix();
            glTranslatef(x, HULL_Y, 0);
            glRotatef(90, 0, 1, 0);
            torus(r, 0.35f);
            glPopMatrix();
        }

        useTexture(rustTex, 0.7f, 0.5f, 0.36f);
        box(12, 17, HULL_Y - 0.3f, HULL_Y + 0.3f, -11, 11);
        box(12, 17, HULL_Y - 8, HULL_Y + 11, -0.3f, 0.3f);
        glPopMatrix();
    }

    void drawInterior(GLUquadric* quad, int rustTex, int metalTex, int deckTex, int woodTex) {
        useTexture(deckTex, 0.75f, 0.75f, 0.72f);
        float fw = chord(0.2f);
        for (float x = -32; x < BREAK - 1; x += 2)
            for (float z = -fw; z < fw - 0.1f; z += fw / 4) {
                glNormal3f(0, 1, 0);
                glBegin(GL_QUADS);
                glTexCoord2f(x / 8, z / 8);                  glVertex3f(x, 0.2f, z);
                glTexCoord2f((x + 2) / 8, z / 8);            glVertex3f(x + 2, 0.2f, z);
                glTexCoord2f((x + 2) / 8, (z + fw / 4) / 8); glVertex3f(x + 2, 0.2f, z + fw / 4);
                glTexCoord2f(x / 8, (z + fw / 4) / 8);       glVertex3f(x, 0.2f, z + fw / 4);
                glEnd();
            }

        float walls[] = { -16, 10, BREAK - 5 };
        for (int k = 0; k < 3; k++) {
            float x = walls[k];
            useTexture(metalTex, 0.6f, 0.65f, 0.55f);
            glNormal3f(-1, 0, 0);
            for (float y = 0.2f; y < HULL_Y + RAD - 1; y += 0.9f) {
                float y2 = y + 0.9f, w1 = chord(y), w2 = chord(y2);
                float in = (k < 2 && y < 10) ? 4.5f : 0;
                for (int s = -1; s <= 1; s += 2) {
                    glBegin(GL_QUADS);
                    glTexCoord2f(in / 8, y / 8);  glVertex3f(x, y, s * in);
                    glTexCoord2f(w1 / 8, y / 8);  glVertex3f(x, y, s * w1);
                    glTexCoord2f(w2 / 8, y2 / 8); glVertex3f(x, y2, s * w2);
                    glTexCoord2f(in / 8, y2 / 8); glVertex3f(x, y2, s * in);
                    glEnd();
                }
            }
            if (k < 2) {
                useTexture(rustTex, 0.7f, 0.5f, 0.35f);
                box(x - 0.4f, x + 0.4f, 0, 10.6f, 4.5f, 5.3f);
                box(x - 0.4f, x + 0.4f, 0, 10.6f, -5.3f, -4.5f);
                box(x - 0.4f, x + 0.4f, 10, 10.8f, -5.3f, 5.3f);
            }
        }

        // غرفة الطوربيد
        for (int i = 0; i < 2; i++) {
            float y = 2.0f + i * 3.0f;
            useTexture(metalTex, 0.55f, 0.6f, 0.5f);
            beam(quad, -31, y, -7, -20, y, -7, 1.1f, 1.1f);
            glPushMatrix();
            glTranslatef(-31, y, -7);
            gluSphere(quad, 1.1f, 12, 10);
            glPopMatrix();
            useTexture(rustTex, 0.5f, 0.35f, 0.25f);
            box(-29, -28.4f, 0, y - 1, -8, -6);
            box(-23, -22.4f, 0, y - 1, -8, -6);
        }
        useTexture(woodTex, 0.8f, 0.65f, 0.45f);
        box(-27, -23, 0, 3.5f, 5, 8.5f);
        box(-26, -23.5f, 3.5f, 6, 5.5f, 8);

        // غرفة التحكم
        useTexture(metalTex, 0.35f, 0.45f, 0.42f);
        box(-9, 7, 0, 5, -9.3f, -7);
        glDisable(GL_TEXTURE_2D);
        for (int i = 0; i < 6; i++) {
            float x = -7.6f + i * 2.6f;
            glColor3f(0.75f, 0.72f, 0.55f);
            glPushMatrix();
            glTranslatef(x, 3.6f, -6.95f);
            gluDisk(quad, 0, 0.8f, 18, 1);
            glColor3f(0.2f, 0.05f, 0.02f);
            beam(quad, 0, 0, 0.05f, 0.6f * cosf(i * 1.3f), 0.6f * sinf(i * 1.3f), 0.05f, 0.08f, 0.03f);
            glPopMatrix();
            glColor3f(i % 2 ? 0.1f : 0.5f, i % 2 ? 0.4f : 0.05f, 0.05f);
            box(x - 0.3f, x + 0.3f, 1.6f, 2.2f, -7, -6.8f);
        }
        useTexture(metalTex, 0.3f, 0.45f, 0.4f);
        box(-4, 2, 5.2f, 8, -8.2f, -8);
        useTexture(metalTex, 0.6f, 0.55f, 0.4f);
        beam(quad, -7, 0, -2.5f, -7, 18, -2.5f, 0.55f, 0.55f);
        beam(quad, -8.6f, 5.2f, -2.5f, -5.4f, 5.2f, -2.5f, 0.2f, 0.2f);

        // غرفة المحركات
        useTexture(metalTex, 0.45f, 0.5f, 0.45f);
        box(13, 21, 0, 3.2f, -8.5f, -4.5f);
        for (int i = 0; i < 4; i++) {
            useTexture(rustTex, 0.75f, 0.55f, 0.4f);
            beam(quad, 14.0f + i * 2, 3.2f, -6.5f, 14.0f + i * 2, 5.4f, -6.5f, 0.8f, 0.8f);
            beam(quad, 14.0f + i * 2, 5.4f, -6.5f, 14.0f + i * 2, 10, -8, 0.25f, 0.25f);
        }
        useTexture(rustTex, 0.9f, 0.65f, 0.4f);
        beam(quad, -31, 13, 6, 22, 13, 6, 0.45f, 0.45f);
        beam(quad, -31, 14.5f, -5, 8, 14.5f, -5, 0.35f, 0.35f);
        beam(quad, 8, 14.5f, -5, 16, 9, -7, 0.35f, 0.35f);
        beam(quad, 12, 10, -8, 22, 10, -8, 0.5f, 0.5f);
    }

}