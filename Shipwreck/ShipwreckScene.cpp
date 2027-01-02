#include "ShipwreckScene.h"
#include "ShipwreckCommon.h"
#include <cmath>

using namespace SWCommon;

namespace SWScene {

    void drawSeabed(GLUquadric* quad, int rustTex, int metalTex, int woodTex) {
        // صخور غير منتظمة
        glDisable(GL_TEXTURE_2D);
        float rocks[10][3] = { { -58,-18,5 },{ -36,19,3 },{ -16,18,2 },{ 30,19,3.5f },{ 54,-22,6 },
                               { 8,-20,3 },{ -30,-18,4 },{ 50,22,3 },{ -64,16,3.5f },{ 18,17,1.5f } };
        for (int r = 0; r < 10; r++) {
            float R = rocks[r][2];
            for (int i = 0; i < 5; i++) {
                glBegin(GL_QUAD_STRIP);
                for (int j = 0; j <= 9; j++)
                    for (int k = 0; k <= 1; k++) {
                        float a = (i + k) * PI / 10, b = (j % 9) * 2 * PI / 9;
                        float d = R * (0.75f + 0.5f * hashf(r * 50 + (i + k) * 9 + j % 9));
                        float c = 0.2f + 0.08f * hashf(r + i);
                        glColor3f(c * 0.85f, c, c);
                        glNormal3f(cosf(a) * cosf(b), sinf(a), cosf(a) * sinf(b));
                        glVertex3f(spreadX(rocks[r][0]) + d * cosf(a) * cosf(b) * 1.3f,
                            d * sinf(a) * 0.7f, spreadZ(rocks[r][1]) + d * cosf(a) * sinf(b));
                    }
                glEnd();
            }
        }

        // ألواح وحطام على الرمل
        useTexture(woodTex, 0.55f, 0.45f, 0.36f);
        for (int i = 0; i < 40; i++) {
            float x = -55 + 110 * hashf(i), z = (16 + 22 * hashf(i + 100)) * (i % 2 ? 1 : -1);
            if (i % 2 && x > -10 && x < 10) continue;
            float a = hashf(i + 200) * 2 * PI, L = 2 + 4 * hashf(i + 300);
            float px = spreadX(x), pz = spreadZ(z);
            beam(quad, px, 0.3f, pz, px + L * cosf(a), 0.3f + hashf(i + 7), pz + L * sinf(a), 0.4f, 0.25f);
        }

        // مرجان متفرع
        glDisable(GL_TEXTURE_2D);
        for (int i = 0; i < 16; i++) {
            float x = -56 + 112 * hashf(i + 400), z = (17 + 15 * hashf(i + 500)) * (i % 2 ? 1 : -1);
            if (i % 2 && x > -12 && x < 12) continue;
            if (i % 3 == 0) glColor3f(0.6f, 0.2f, 0.25f);
            else if (i % 3 == 1) glColor3f(0.65f, 0.4f, 0.15f);
            else glColor3f(0.4f, 0.2f, 0.5f);
            x = spreadX(x);
            z = spreadZ(z);
            for (int b = 0; b < 6; b++) {
                float a = b * 1.05f, h = 1.5f + 2 * hashf(i * 6 + b);
                float tx = x + cosf(a), tz = z + sinf(a);
                beam(quad, x, 0, z, tx, h, tz, 0.3f, 0.18f);
                beam(quad, tx, h, tz, tx + cosf(a + 1), h + 1.2f, tz + sinf(a + 1), 0.18f, 0.05f);
                beam(quad, tx, h, tz, tx + cosf(a - 1) * 0.5f, h + 1.6f, tz + sinf(a - 1) * 0.5f, 0.15f, 0.05f);
            }
        }

        // صفائح متطايرة حول مكان الكسر
        for (int i = 0; i < 45; i++) {
            float x = 22 + 24 * hashf(i + 600), z = -22 + 38 * hashf(i + 601);
            if (x < 30 && fabsf(z) < 12) continue;
            useTexture(rustTex, 0.7f, 0.55f, 0.42f);
            glPushMatrix();
            glTranslatef(spreadX(x), 0.3f, spreadZ(z));
            glRotatef(360 * hashf(i + 602), 0, 1, 0);
            glRotatef(35 * hashf(i + 603) - 17, 1, 0, 1);
            box(-1 - hashf(i), 1 + hashf(i + 1), -0.1f, 0.1f, -0.8f, 0.8f);
            glPopMatrix();
        }

        // طوربيد على الرمل
        useTexture(metalTex, 0.45f, 0.45f, 0.35f);
        beam(quad, -20, 0.9f, 29, -8, 0.6f, 34, 1.0f, 1.0f);
        beam(quad, -8, 0.6f, 34, -5.5f, 0.5f, 35, 1.0f, 0.2f);

        // رواسب رملية تدفن أسفل الهيكل
        glDisable(GL_TEXTURE_2D);
        for (int i = 0; i < 26; i++) {
            float x = -42 + 2.7f * i, side = (i % 2) ? 1.0f : -1.0f;
            if (side > 0 && x > -11 && x < 11) continue;
            glColor3f(0.36f, 0.33f, 0.24f);
            glPushMatrix();
            glTranslatef(x, -0.5f, side * (radiusAt(x) - 1.5f));
            glScalef(3.5f + 2 * hashf(i), 1.6f + 1.4f * hashf(i + 1), 2.5f);
            gluSphere(quad, 1.0f, 10, 7);
            glPopMatrix();
        }
    }

    void drawDoor(GLUquadric* quad, int rustTex, int metalTex, float doorSlide) {
        // الغطاء الدائري العلوي الثابت
        glPushMatrix();
        glTranslatef(0, HULL_Y + RAD + 0.15f, 0);

        useTexture(metalTex, 0.65f, 0.62f, 0.52f);
        glPushMatrix();
        glRotatef(-90, 1, 0, 0);
        gluDisk(quad, 0, 3.2f, 40, 2);
        glPopMatrix();

        useTexture(rustTex, 0.75f, 0.48f, 0.28f);
        glPushMatrix();
        glRotatef(-90, 1, 0, 0);
        torus(3.2f, 0.28f);
        glPopMatrix();

        useTexture(metalTex, 0.8f, 0.75f, 0.6f);
        glPushMatrix();
        glRotatef(-90, 1, 0, 0);
        torus(1.0f, 0.16f);
        beam(quad, -1.0f, 0, 0, 1.0f, 0, 0, 0.12f, 0.12f);
        beam(quad, 0, -1.0f, 0, 0, 1.0f, 0, 0.12f, 0.12f);
        glPopMatrix();

        useTexture(rustTex, 0.5f, 0.4f, 0.3f);
        for (int i = 0; i < 8; i++) {
            float a = i * 2.0f * PI / 8.0f;
            glPushMatrix();
            glTranslatef(2.7f * cosf(a), 0.05f, 2.7f * sinf(a));
            gluSphere(quad, 0.12f, 8, 6);
            glPopMatrix();
        }
        glPopMatrix();

        // الباب الجانبي المنزلق
        useTexture(metalTex, 0.85f, 0.65f, 0.45f);
        for (float a = -47; a < 9.9f; a += 5.7f) {
            glBegin(GL_QUAD_STRIP);
            for (int j = 0; j <= 12; j++) {
                float x = -6.2f + j * 12.4f / 12 + doorSlide;
                for (int k = 0; k < 2; k++) {
                    float b = (a + k * 5.7f) * DEG, r = RAD + 0.45f;
                    glNormal3f(0, sinf(b), cosf(b));
                    glTexCoord2f(x / 10, b);
                    glVertex3f(x, HULL_Y + r * sinf(b), r * cosf(b));
                }
            }
            glEnd();
        }

        // دولاب قفل الباب الجانبي
        useTexture(rustTex, 0.9f, 0.6f, 0.3f);
        glPushMatrix();
        glTranslatef(doorSlide, 5, sqrtf((RAD + 0.9f) * (RAD + 0.9f) - 9));
        glRotatef(doorSlide * 30, 0, 0, 1);
        torus(1.6f, 0.25f);
        beam(quad, -1.6f, 0, 0, 1.6f, 0, 0, 0.18f, 0.18f);
        beam(quad, 0, -1.6f, 0, 0, 1.6f, 0, 0.18f, 0.18f);
        glPopMatrix();
    }

    void drawMachines(GLUquadric* quad, int rustTex, int metalTex, float gearAngle, float time) {
        // تروس متشابكة
        float gz[] = { -1.5f, 4.9f }, gr[] = { 3.5f, 2.3f };
        int   gt[] = { 14, 10 };
        useTexture(metalTex, 0.8f, 0.6f, 0.35f);
        for (int k = 0; k < 2; k++) {
            glPushMatrix();
            glTranslatef(BREAK - 6, 6, gz[k]);
            glRotatef(-90, 0, 1, 0);
            glRotatef(k == 0 ? gearAngle : -gearAngle * 1.4f + 18, 0, 0, 1);
            torus(gr[k] - 0.3f, 0.45f);
            for (int i = 0; i < gt[k]; i++) {
                glPushMatrix();
                glRotatef(i * 360.0f / gt[k], 0, 0, 1);
                box(gr[k], gr[k] + 0.8f, -0.35f, 0.35f, -0.4f, 0.4f);
                if (i % 3 == 0) beam(quad, 0, 0, 0, gr[k], 0, 0, 0.25f, 0.25f);
                glPopMatrix();
            }
            beam(quad, 0, 0, -1, 0, 0, 1, 0.6f, 0.6f);
            glPopMatrix();
        }

        // مكابس المحرك
        for (int i = 0; i < 4; i++) {
            float y = 5.8f + 0.9f * sinf(gearAngle * DEG * 3 + i * 1.6f);
            useTexture(metalTex, 0.8f, 0.8f, 0.82f);
            beam(quad, 14.0f + i * 2, y, -5.4f, 14.0f + i * 2, y + 1, -5.4f, 0.6f, 0.6f);
            beam(quad, 14.0f + i * 2, 3.2f, -5.4f, 14.0f + i * 2, y, -5.4f, 0.2f, 0.2f);
        }

        // دولاب التحكم
        useTexture(rustTex, 0.8f, 0.45f, 0.3f);
        glPushMatrix();
        glTranslatef(5, 6.5f, -7.5f);
        glRotatef(40 * sinf(time * 0.7f), 0, 0, 1);
        torus(1.4f, 0.18f);
        beam(quad, -1.4f, 0, 0, 1.4f, 0, 0, 0.1f, 0.1f);
        beam(quad, 0, -1.4f, 0, 0, 1.4f, 0, 0.1f, 0.1f);
        glPopMatrix();

        // المروحتان على المؤخرة المنفصلة
        glPushMatrix();
        glTranslatef(37, -1.5f, -4);
        glRotatef(16, 0, 1, 0);
        glRotatef(22, 1, 0, 0);
        glRotatef(-5, 0, 0, 1);
        for (int s = -1; s <= 1; s += 2) {
            useTexture(metalTex, 0.75f, 0.58f, 0.3f);
            beam(quad, 12, HULL_Y - 1, s * 5.0f, 18.5f, HULL_Y - 1, s * 5.0f, 0.6f, 0.6f);
            glPushMatrix();
            glTranslatef(19, HULL_Y - 1, s * 5.0f);
            glRotatef(90, 0, 1, 0);
            float t = time + (s < 0 ? 2.6f : 0.0f);
            float drift = 14.0f * t + 22.0f * sinf(0.8f * t) + 8.0f * sinf(2.1f * t);
            glRotatef(drift * s, 0, 0, 1);
            gluSphere(quad, 1.0f, 12, 8);
            for (int i = 0; i < 4; i++) {
                if (s < 0 && i == 2) continue;
                glPushMatrix();
                glRotatef(i * 90.0f, 0, 0, 1);
                glTranslatef(2.4f, 0, 0);
                glRotatef(35, 1, 0, 0);
                glScalef(2.2f, 1.0f, 0.16f);
                gluSphere(quad, 1.0f, 12, 8);
                glPopMatrix();
            }
            glPopMatrix();
        }
        glPopMatrix();
    }

    void drawLife(GLUquadric* quad, float time) {
        glDisable(GL_TEXTURE_2D);
        // أعشاب بحرية تتمايل (مخففة)
        for (int i = 0; i < 24; i++) {
            float x = -58 + 116 * hashf(i + 700);
            float z = (14.5f + 14 * hashf(i + 800)) * (i % 2 ? 1 : -1);
            if (i % 2 && x > -11 && x < 11) continue;
            float H = 3 + 5 * hashf(i + 900);
            x = spreadX(x);
            z = spreadZ(z);
            glColor3f(0.05f, 0.25f + 0.25f * hashf(i), 0.15f);
            glNormal3f(0, 0.5f, 1);
            glBegin(GL_QUAD_STRIP);
            for (int j = 0; j <= 4; j++) {
                float sway = sinf(time * 1.5f + i + j * 0.6f) * j * 0.18f;
                float w = 0.45f * (1 - j / 5.0f);
                glVertex3f(x + sway - w, H * j / 4, z);
                glVertex3f(x + sway + w, H * j / 4, z + sway * 0.3f);
            }
            glEnd();
        }

        // سرب أسماك يدور حول الصاري (مخفف)
        for (int i = 0; i < 14; i++) {
            float a = time * 0.35f + i * 0.26f + hashf(i) * 0.5f;
            float R = 24 + 7 * hashf(i + 30);
            float y = 29 + 8 * hashf(i + 40) + sinf(time + i);
            glPushMatrix();
            glTranslatef(R * cosf(a), y, R * sinf(a));
            glRotatef(-a * 180 / PI - 90, 0, 1, 0);
            glColor3f(0.5f, 0.65f, 0.7f);
            glPushMatrix();
            glScalef(1.1f, 0.4f, 0.22f);
            gluSphere(quad, 1.0f, 5, 4);
            glPopMatrix();
            float tail = 0.3f * sinf(time * 9 + i);
            glBegin(GL_TRIANGLES);
            glVertex3f(-0.9f, 0, 0);
            glVertex3f(-1.8f, 0.5f, tail);
            glVertex3f(-1.8f, -0.5f, tail);
            glEnd();
            glPopMatrix();
        }
    }

    void drawLamp(GLUquadric* quad, bool lightOn, int frameCounter, float time) {
        bool red = frameCounter < 30;
        float g = red ? 0.08f : 0.7f;
        GLfloat color[] = { 1.0f, g, 0.0f, 1.0f };
        GLfloat dim[] = { 0.2f, g * 0.2f, 0.0f, 1.0f };
        GLfloat none[] = { 0, 0, 0, 1 };

        glPushMatrix();
        glTranslatef(1, 13.4f, 0);
        glRotatef(10 * sinf(time * 1.4f), 1, 0, 0);
        GLfloat pos[] = { 0, -2.2f, 0, 1 };
        if (lightOn) {
            glLightfv(GL_LIGHT3, GL_POSITION, pos);
            glLightfv(GL_LIGHT3, GL_DIFFUSE, color);
            glLightfv(GL_LIGHT3, GL_AMBIENT, dim);
            glLightfv(GL_LIGHT3, GL_SPECULAR, color);
            glLightf(GL_LIGHT3, GL_CONSTANT_ATTENUATION, 0.8f);
            glLightf(GL_LIGHT3, GL_LINEAR_ATTENUATION, 0.02f / SCALE);
            glLightf(GL_LIGHT3, GL_QUADRATIC_ATTENUATION, 0.003f / (SCALE * SCALE));
            glEnable(GL_LIGHT3);
        }
        else {
            glDisable(GL_LIGHT3);
        }

        glDisable(GL_TEXTURE_2D);
        glColor3f(0.2f, 0.18f, 0.15f);
        beam(quad, 0, 0, 0, 0, -1.6f, 0, 0.08f, 0.08f);
        beam(quad, 0, -1.6f, 0, 0, -1.9f, 0, 0.2f, 0.7f);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, lightOn ? color : none);
        glTranslatef(0, -2.4f, 0);
        gluSphere(quad, 0.55f, 14, 10);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, none);
        glPopMatrix();
    }

    void drawGlass(GLUquadric* quad) {
        glDisable(GL_TEXTURE_2D);
        glColor4f(0.35f, 0.75f, 0.85f, 0.3f);
        for (int i = 0; i < NPORTS; i++)
            for (int side = -1; side <= 1; side += 2) {
                float z = side * sqrtf(RAD * RAD - (PORT_Y - HULL_Y) * (PORT_Y - HULL_Y));
                glPushMatrix();
                glTranslatef(PORTS[i], PORT_Y, z - side * 0.2f);
                gluDisk(quad, 0, PORT_R + 0.15f, 24, 1);
                glPopMatrix();
            }
    }

    void drawSunRays(float time) {
        glDisable(GL_LIGHTING);
        glDisable(GL_FOG);
        glDisable(GL_TEXTURE_2D);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        float rays[5][3] = { { -30,-6,8 },{ -8,4,13 },{ 8,-2,7 },{ 24,8,10 },{ 40,-10,6 } };
        for (int i = 0; i < 5; i++) {
            float x = rays[i][0], z = rays[i][1], w = rays[i][2];
            float al = 0.028f + 0.008f * sinf(time * 0.8f + i * 2);
            glBegin(GL_QUAD_STRIP);
            for (int j = 0; j <= 20; j++) {
                float a = j * 2 * PI / 20;
                glColor4f(0.5f, 0.8f, 1.0f, al);
                glVertex3f(x + 8 + w * 0.3f * cosf(a), 70, z + w * 0.3f * sinf(a));
                glColor4f(0.3f, 0.6f, 0.9f, 0.0f);
                glVertex3f(x + w * cosf(a), 1, z + w * sinf(a));
            }
            glEnd();
        }
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glPointSize(3.0f);
        glEnable(GL_POINT_SMOOTH);
        glBegin(GL_POINTS);
        glColor4f(0.8f, 0.95f, 1.0f, 0.55f);
        for (int i = 0; i < 120; i++) {
            float y = fmodf(hashf(i) * 45 + time * (1.5f + 2 * hashf(i + 1)), 45.0f);
            glVertex3f(-45 + 90 * hashf(i + 2) + sinf(time + i) * 0.5f, y + 17,
                -12 + 24 * hashf(i + 3));
        }
        glEnd();
    }

}