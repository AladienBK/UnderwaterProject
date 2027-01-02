#include "ControlRoomExterior.h"
#include "ControlRoomCommon.h"
#include "ControlRoomTextures.h"
#include <cmath>

namespace CRExterior {
    using namespace CR;
    using namespace CRTextures;

    // رسم دعامة خارجية مائلة
    static void drawSupport(GLUquadric* q, float x, float z, float angle) {
        glPushMatrix();
        glTranslatef(x, 0, z);
        glRotatef(angle, 0, 1, 0);
        steel();
        drawBox(-1.6f, 1.6f, 0, 1, 0, 3.8f);
        drawBox(-1.05f, 1.05f, 1, 15, 0, 1);
        drawBox(-1.3f, 1.3f, 15, 16, 0, 1.55f);
        metal();
        glPushMatrix();
        glTranslatef(0, 1, 3);
        glRotatef(-20, 1, 0, 0);
        drawBox(-0.74f, 0.74f, -0.2f, 6.3f, -0.5f, 0.5f);
        glPopMatrix();
        drawBox(-0.36f, 0.36f, 7, 14.6f, 1, 1.12f);
        trim();
        drawBox(-1.12f, 1.12f, 12.6f, 13.35f, 0, 1.22f);
        for (int side = -1; side <= 1; side += 2) {
            tube(q, 'Y', side * 1.15f, 1, 2.85f, 0.20f, 0.18f);
        }
        glPopMatrix();
    }

    // رسم خزان أكسجين/ضغط خارجي
    static void drawTank(GLUquadric* q, float z) {
        glPushMatrix();
        glTranslatef(-35.3f, 0, z);
        steel();
        drawBox(-2.8f, 3.3f, 0, 0.7f, -2.8f, 2.8f);
        tube(q, 'Y', 0, 0.7f, 0, 2.04f, 1.6f);
        glColor3f(0.86f, 0.93f, 0.92f);
        tube(q, 'Y', 0, 3, 0, 2.35f, 7.5f);
        joint(q, 0, 3, 0, 2.35f);
        joint(q, 0, 10.5f, 0, 2.35f);
        for (int yIndex = 0; yIndex < 2; ++yIndex) {
            float y = yIndex == 0 ? 3.2f : 9.5f;
            steel();
            tube(q, 'Y', 0, y, 0, 2.47f, 0.62f);
            drawBox(2, 3.3f, y - 0.2f, y + 0.82f, -0.9f, 0.9f);
            trim();
            tube(q, 'Y', 0, y + 0.64f, 0, 2.38f, 0.24f);
        }
        glColor3f(0.04f, 0.56f, 0.64f);
        tube(q, 'Y', 0, 6, 0, 2.38f, 1.24f);
        steel();
        tube(q, 'Y', 0, 12.6f, 0, 0.65f, 0.8f);
        trim();
        tube(q, 'Y', 0, 13.4f, 0, 0.28f, 0.75f);
        joint(q, 0, 14.15f, 0, 0.28f);
        tube(q, 'X', 0, 14.15f, 0, 0.28f, 3.3f);
        steel();
        tube(q, 'X', 2.9f, 14.15f, 0, 0.52f, 0.4f);
        glPopMatrix();
    }

    // رسم أنابيب التبريد الجانبية
    static void drawCoolingPipes(GLUquadric* q) {
        for (int yIndex = 0; yIndex < 2; ++yIndex) {
            float y = yIndex == 0 ? 0.88f : 2.1f;
            if (y < 1) metal(); else trim();
            tube(q, 'Z', 33.25f, y, -13, 0.41f, 26);
            for (int zIndex = 0; zIndex < 2; ++zIndex) {
                float z = zIndex == 0 ? -13.0f : 13.0f;
                joint(q, 33.25f, y, z, 0.41f);
                tube(q, 'X', 32, y, z, 0.41f, 1.25f);
            }
            steel();
            for (int z = -10; z <= 10; z += 5) {
                tube(q, 'Z', 33.25f, y, z - 0.18f, 0.52f, 0.36f);
                drawBox(32, 33.2f, y - 0.24f, y + 0.24f, z - 0.16f, z + 0.16f);
            }
        }
        for (int zIndex = 0; zIndex < 2; ++zIndex) {
            float z = zIndex == 0 ? -6.0f : 6.0f;
            metal();
            tube(q, 'Y', 33.25f, 2.1f, z, 0.36f, 10.4f);
            joint(q, 33.25f, 12.5f, z, 0.36f);
            tube(q, 'X', 32, 12.5f, z, 0.36f, 1.25f);
            steel();
            const float yValues[] = { 3.0f, 6.6f, 10.5f };
            for (int yIndex = 0; yIndex < 3; ++yIndex) {
                float y = yValues[yIndex];
                tube(q, 'Y', 33.25f, y, z, 0.5f, 0.4f);
                tube(q, 'X', 32, y + 0.2f, z, 0.19f, 1.25f);
            }
            tube(q, 'X', 33.4f, 5, z, 0.24f, 0.6f);
            glColor3f(0.95f, 0.18f, 0.08f);
            tube(q, 'X', 34, 5, z, 0.65f, 0.18f);
            trim();
            drawBox(34.18f, 34.3f, 4.92f, 5.08f, z - 0.52f, z + 0.52f);
        }
    }

    static void drawRearCoolers(GLUquadric* q) {
        steel();
        tube(q, 'X', -12, 4, -25.1f, 0.48f, 24);
        for (int xIndex = 0; xIndex < 2; ++xIndex) {
            float x = xIndex == 0 ? -16.0f : 16.0f;
            glPushMatrix();
            glTranslatef(x, 0, -24);
            steel();
            drawBox(-4.3f, 4.3f, 1, 11, -2, 0);
            glColor3f(0.06f, 0.13f, 0.17f);
            drawBox(-3.85f, 3.85f, 1.6f, 10.4f, -2.15f, -2);
            metal();
            horizontalSlots(-3.65f, 3.65f, 2.0f, 0.85f, 0.30f, -2.48f, -2.15f, 10);
            trim();
            drawBox(-4.3f, 4.3f, 11, 11.4f, -2.1f, 0);
            glPopMatrix();
        }
    }

    static void drawVent(GLUquadric* q, float x) {
        glPushMatrix();
        glTranslatef(x, 16, -6);
        steel();
        drawBox(-4, 4, 0, 0.62f, -4, 4);
        metal();
        tube(q, 'Y', 0, 0.62f, 0, 3.75f, 0.36f);
        glColor3f(0.04f, 0.10f, 0.14f);
        tube(q, 'Y', 0, 0.98f, 0, 3.35f, 0.1f);
        steel();
        tube(q, 'Y', 0, 1.08f, 0, 0.39f, 0.22f);
        steel();
        for (int zIndex = 0; zIndex < 2; ++zIndex) {
            float z = zIndex == 0 ? -3.64f : 3.64f;
            drawBox(-3.3f, 3.3f, 0.62f, 1.65f, z - 0.15f, z + 0.15f);
        }
        for (int i = -2; i <= 2; ++i)
            tube(q, 'Z', i * 1.3f, 1.56f, -3.7f, 0.075f, 7.4f);
        glPopMatrix();
    }

    static void drawRoofBase(GLUquadric* q) {
        drawVent(q, -19);
        drawVent(q, 19);
        steel();
        tube(q, 'Y', -8, 16, 2, 2.45f, 0.55f);
        metal();
        tube(q, 'Y', -8, 16.55f, 2, 0.68f, 2.2f);
        trim();
        tube(q, 'Y', -8, 17.2f, 2, 0.76f, 0.3f);

        steel();
        drawBox(7, 14, 16, 16.8f, -3.5f, -0.5f);
        for (int xIndex = 0; xIndex < 2; ++xIndex) {
            float x = xIndex == 0 ? 9.0f : 12.0f;
            float height = x == 9 ? 23.0f : 21.0f;
            metal();
            tube(q, 'Y', x, 16.8f, -2, 0.45f, 1.6f);
            tube(q, 'Y', x, 18.4f, -2, 0.15f, height - 18.7f);
            trim();
            tube(q, 'Y', x, 17.75f, -2, 0.49f, 0.32f);
            joint(q, x, height - 0.3f, -2, 0.30f);
        }
        steel();
        tube(q, 'Y', 0, 16, 18, 0.95f, 0.45f);
        tube(q, 'Y', 0, 16.45f, 18, 0.52f, 0.7f);
    }

    static void drawPressureLines(GLUquadric* q) {
        for (int xIndex = 0; xIndex < 2; ++xIndex) {
            float x = xIndex == 0 ? -8.0f : 8.0f;
            trim();
            tube(q, 'Z', x, 13.5f, 24, 0.43f, 12);
            joint(q, x, 13.5f, 36, 0.43f);
            tube(q, 'Y', x, 12, 36, 0.43f, 1.5f);
            steel();
            const float zValues[] = { 25.0f, 30.0f, 34.0f };
            for (int zIndex = 0; zIndex < 3; ++zIndex) {
                float z = zValues[zIndex];
                drawBox(x - 0.32f, x + 0.32f, 12, 13.5f, z - 0.25f, z + 0.25f);
                tube(q, 'Z', x, 13.5f, z - 0.28f, 0.56f, 0.56f);
            }
            tube(q, 'Y', x, 13.5f, 27, 0.18f, 0.9f);
            glColor3f(1, 0.13f, 0.06f);
            drawBox(x - 0.85f, x + 0.85f, 14.4f, 14.65f, 26.82f, 27.18f);
        }
        steel();
        drawBox(-3.8f, 3.8f, 12, 12.35f, 28, 35);
        metal();
        for (int i = -4; i <= 4; ++i)
            drawBox(i * 0.8f - 0.16f, i * 0.8f + 0.16f, 12.35f, 12.58f, 28.2f, 34.8f);
    }

    static void drawRoofConduits(GLUquadric* q) {
        steel();
        drawBox(-3, 3, 16, 17.45f, -16.8f, -12);
        metal();
        drawBox(-3.15f, 3.15f, 17.45f, 17.72f, -16.95f, -11.85f);
        for (int xIndex = 0; xIndex < 2; ++xIndex) {
            float x = xIndex == 0 ? -1.9f : 1.9f;
            trim();
            drawBox(x - 0.18f, x + 0.18f, 17.72f, 17.84f, -16.9f, -11.9f);
        }
        for (int lane = 0; lane < 2; ++lane) {
            float z = -14.9f + lane * 1.25f;
            if (lane == 0) metal(); else trim();
            for (float side = -1; side <= 1; side += 2) {
                float x = side * (19.8f - lane * 1.6f);
                float start = side < 0 ? x : 3.0f;
                tube(q, 'X', start, 16.4f, z, 0.28f, std::fabs(x) - 3);
                joint(q, x, 16.4f, z, 0.28f);
                tube(q, 'Z', x, 16.4f, z, 0.28f, -10 - z);
            }
        }
        steel();
        const float xValues[] = { -15.0f, -7.0f, 7.0f, 15.0f };
        for (int xIndex = 0; xIndex < 4; ++xIndex) {
            float x = xValues[xIndex];
            drawBox(x - 0.22f, x + 0.22f, 16, 16.8f, -15.55f, -13.1f);
        }
    }

    // رسم لوحة اسم المحطة المضيئة (ABYSS-01)
    static void drawNameplate() {
        const int rows[8][7] = {
            { 14, 17, 17, 31, 17, 17, 17 },{ 30, 17, 17, 30, 17, 17, 30 },
            { 17, 17, 10, 4, 4, 4, 4 },{ 15, 16, 16, 14, 1, 1, 30 },
            { 15, 16, 16, 14, 1, 1, 30 },{ 0, 0, 0, 31, 0, 0, 0 },
            { 14, 17, 17, 17, 17, 17, 14 },{ 4, 12, 4, 4, 4, 4, 14 }
        };
        steel();
        drawBox(-6.1f, 6.1f, 10.02f, 11.98f, 40, 40.38f);
        beginEmission();
        glBegin(GL_QUADS);
        for (int letter = 0; letter < 8; ++letter) {
            if (letter < 5) glColor3f(0.75f, 0.96f, 1);
            else glColor3f(1, 0.66f, 0.18f);
            for (int row = 0; row < 7; ++row) {
                for (int col = 0; col < 5; ++col) {
                    if ((rows[letter][row] & (16 >> col)) == 0) continue;
                    float x = -4.7f + letter * 1.2f + col * 0.2f;
                    float y = 11.7f - row * 0.2f;
                    glVertex3f(x, y - 0.2f, 40.52f);
                    glVertex3f(x + 0.2f, y - 0.2f, 40.52f);
                    glVertex3f(x + 0.2f, y, 40.52f);
                    glVertex3f(x, y, 40.52f);
                }
            }
        }
        glEnd();
        endEmission();
    }

    static void drawFacade() {
        drawNameplate();
        steel();
        for (int pIndex = 0; pIndex < 4; ++pIndex) {
            const Lamp& p = frontLamps[pIndex];
            drawBox(p.x - 1.65f, p.x + 1.65f, p.y - 0.48f, p.y + 0.48f, p.z, p.z + 0.48f);
        }
        for (float sign = -1; sign <= 1; sign += 2) {
            float x = sign * 11.2f;
            steel();
            drawBox(x - 0.6f, x + 0.6f, 0, 12, 40, 40.55f);
            trim();
            drawBox(x - 0.7f, x + 0.7f, 7.2f, 8, 40, 40.64f);
            x = sign * 8.5f;
            steel();
            drawBox(x - 1.5f, x + 1.5f, 1.65f, 4.65f, 40, 40.24f);
            metal();
            horizontalSlots(x - 1.26f, x + 1.26f, 2.0f, 0.51f, 0.22f, 40.24f, 40.4f, 5);
            glPushMatrix();
            glTranslatef(sign * 12, 0, 31.5f);
            glRotatef(sign * 90, 0, 1, 0);
            steel();
            drawBox(-7.5f, 7.5f, 0.2f, 1.3f, 0, 0.54f);
            drawBox(-7.5f, 7.5f, 10.6f, 12, 0, 0.54f);
            for (int uIndex = 0; uIndex < 2; ++uIndex) {
                float u = uIndex == 0 ? -6.5f : 6.5f;
                steel();
                drawBox(u - 0.54f, u + 0.54f, 1.3f, 10.6f, 0, 0.5f);
                trim();
                drawBox(u - 0.59f, u + 0.59f, 7.2f, 8, 0, 0.62f);
            }
            glPopMatrix();
        }
    }

    static void drawRotor(float x, float angle) {
        glPushMatrix();
        glTranslatef(x, 17.28f, -6);
        glRotatef(angle, 0, 1, 0);
        metal();
        for (int blade = 0; blade < 6; ++blade) {
            glPushMatrix();
            glRotatef(blade * 60.0f, 0, 1, 0);
            glRotatef(12, 0, 0, 1);
            drawBox(-0.49f, 0.49f, -0.06f, 0.06f, 0.38f, 3.05f);
            glPopMatrix();
        }
        trim();
        drawBox(-0.52f, 0.52f, -0.17f, 0.17f, -0.52f, 0.52f);
        glPopMatrix();
    }

    static void drawDish() {
        for (int face = 1; face >= -1; face -= 2) {
            if (face == 1) glColor3f(0.83f, 0.92f, 0.98f); else steel();
            for (int ring = 0; ring < 6; ++ring) {
                glBegin(GL_QUAD_STRIP);
                for (int i = 0; i <= 36; ++i) {
                    float angle = face * i * 6.2831853f / 36;
                    for (int edge = 0; edge <= 1; ++edge) {
                        float r = (ring + edge) * 0.65f;
                        float x = r * std::cos(angle), y = r * std::sin(angle);
                        float scale = face / std::sqrt(1 + 0.04f * r * r);
                        glNormal3f(-0.2f * x * scale, -0.2f * y * scale, scale);
                        glVertex3f(x, y, 0.1f * r * r);
                    }
                }
                glEnd();
            }
        }
        steel();
        for (int arm = 0; arm < 3; ++arm) {
            glPushMatrix();
            glRotatef(arm * 120.0f, 0, 0, 1);
            glTranslatef(0, 0, 2.6f);
            glRotatef(-25, 1, 0, 0);
            drawBox(-0.07f, 0.07f, -0.1f, 3.75f, -0.07f, 0.07f);
            glPopMatrix();
        }
        trim();
        drawBox(-0.32f, 0.32f, -0.32f, 0.32f, 2.3f, 2.95f);
    }

    void drawExterior(int serviceTex) {
        GLUquadric* q = gluNewQuadric();
        if (!q) return;
        gluQuadricTexture(q, GL_TRUE);
        useTexture(serviceTex);

        for (float sign = -1; sign <= 1; sign += 2) {
            drawSupport(q, sign * 24.6f, 24, 0);
            drawSupport(q, sign * 24.6f, -24, 180);
            drawSupport(q, 32, sign * 17.2f, 90);
            drawSupport(q, -32, sign * 17.2f, -90);
            drawTank(q, sign * 4.25f);
        }
        drawCoolingPipes(q);
        drawRearCoolers(q);
        drawFacade();
        drawPressureLines(q);
        drawRoofBase(q);
        drawRoofConduits(q);
        glDisable(GL_TEXTURE_2D);
        gluDeleteQuadric(q);
    }

    void drawRoofMotion(int serviceTex, float fanAngle, float dishAngle) {
        useTexture(serviceTex);
        drawRotor(-19, fanAngle);
        drawRotor(19, -fanAngle);
        glDisable(GL_TEXTURE_2D);

        glPushMatrix();
        glTranslatef(-8, 18.75f, 2);
        glRotatef(dishAngle, 0, 1, 0);
        glRotatef(-45, 1, 0, 0);
        drawDish();
        glPopMatrix();
    }
}
