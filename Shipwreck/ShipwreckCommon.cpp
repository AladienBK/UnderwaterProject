#include "ShipwreckCommon.h"
#include <cmath>

namespace SWCommon {
    const float ORIGIN_X = 132.0f, ORIGIN_Y = -28.0f, ORIGIN_Z = 120.0f;
    const float PI = 3.14159265f, DEG = 3.14159265f / 180.0f;
    const float TILT = 3.0f, LIFT = 0.7f;
    const float SCALE = 160.0f / 104.9f;
    const float CENTER_X = 6.46f, CENTER_Z = 0.0f;
    const float NOSE = -46.0f, CYL = -30.0f, BREAK = 28.0f;
    const float RAD = 11.0f, HULL_Y = 8.0f;
    const float PORTS[4] = { -25, -19, 14, 20 };
    const int NPORTS = 4;
    const float PORT_Y = 6.5f, PORT_R = 1.3f;

    float spreadX(float x) { return CENTER_X + (x + 3.33f) * 0.78f; }
    float spreadZ(float z) { return z * 1.2f; }

    float hashf(int n) {
        float v = sinf(n * 12.9898f) * 43758.5453f;
        return v - floorf(v);
    }

    float radiusAt(float x) {
        if (x >= CYL) return RAD;
        float k = (CYL - x) / (CYL - NOSE);
        if (k > 1) k = 1;
        return RAD * sqrtf(1.0f - k * k * 0.97f);
    }

    float dent(float x, float a) {
        float d[4][4] = { { -31, 40, 6, 2.2f },{ -14, 120, 7, 2.6f },{ 18, 60, 6, 1.8f },{ 8, 165, 8, 2.0f } };
        float sum = 0;
        for (int i = 0; i < 4; i++) {
            float dx = x - d[i][0], da = (a - d[i][1]) * DEG * RAD;
            float q = (dx * dx + da * da) / (d[i][2] * d[i][2]);
            if (q < 1) sum += d[i][3] * (1 - q) * (1 - q);
        }
        return sum;
    }

    float chord(float y) {
        float r = RAD - 0.5f, d = r * r - (y - HULL_Y) * (y - HULL_Y);
        return d > 0 ? sqrtf(d) : 0;
    }

    void hullPoint(float x, float a, float off, float* p) {
        float r = radiusAt(x) - dent(x, a) + off;
        p[0] = x;
        p[1] = HULL_Y + r * sinf(a * DEG);
        p[2] = r * cosf(a * DEG);
    }

    bool isHole(float x, float a) {
        float r = radiusAt(x), y = HULL_Y + r * sinf(a * DEG);
        float z = r * cosf(a * DEG);
        if (z > 0 && x > -6 && x < 6 && y < 9.5f) return true;

        float dx0 = x, dz0 = (a - 90.0f) * DEG * RAD;
        if (dx0 * dx0 + dz0 * dz0 < 3.2f * 3.2f) return true;
        for (int i = 0; i < NPORTS; i++) {
            float dx = x - PORTS[i], dy = y - PORT_Y;
            if (dx * dx + dy * dy < PORT_R * PORT_R) return true;
        }
        float h[7][4] = { { -3,62,8,28 },{ 16,115,6,22 },{ -22,75,4,20 },{ 22,45,5,16 },
                          { 4,135,7,20 },{ -36,70,3,22 },{ 10,40,2.5f,12 } };
        for (int i = 0; i < 7; i++) {
            float dx = (x - h[i][0]) / h[i][2], da = (a - h[i][1]) / h[i][3];
            float jag = hashf((int)(x * 2) * 7 + (int)(a / 5) * 31 + i);
            if (dx * dx + da * da < 1.25f - 0.6f * jag) return true;
        }
        if (x > BREAK - 4 * hashf((int)((a + 180) / 9) + 3)) return true;
        return false;
    }

    void useTexture(int tex, float r, float g, float b) {
        if (tex != -1) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, tex);
        }
        else {
            glDisable(GL_TEXTURE_2D);
        }
        glColor3f(r, g, b);
    }

    void box(float x0, float x1, float y0, float y1, float z0, float z1) {
        float w = x1 - x0, h = y1 - y0, d = z1 - z0;
        float f[6][12] = {
            { x0,y0,z1,  w,0,0,  0,h,0,  0,0,1 },{ x1,y0,z0, -w,0,0,  0,h,0,  0,0,-1 },
            { x1,y0,z1,  0,0,-d, 0,h,0,  1,0,0 },{ x0,y0,z0,  0,0,d,  0,h,0, -1,0,0 },
            { x0,y1,z1,  w,0,0,  0,0,-d, 0,1,0 },{ x0,y0,z0,  w,0,0,  0,0,d,  0,-1,0 }
        };
        for (int k = 0; k < 6; k++) {
            float* p = f[k];
            int nu = (int)((fabsf(p[3]) + fabsf(p[4]) + fabsf(p[5])) / 3) + 1;
            int nv = (int)((fabsf(p[6]) + fabsf(p[7]) + fabsf(p[8])) / 3) + 1;
            glNormal3f(p[9], p[10], p[11]);
            glBegin(GL_QUADS);
            for (int i = 0; i < nu; i++)
                for (int j = 0; j < nv; j++)
                    for (int c = 0; c < 4; c++) {
                        float a = (float)(i + (c == 1 || c == 2)) / nu;
                        float b = (float)(j + (c >= 2)) / nv;
                        float x = p[0] + a * p[3] + b * p[6];
                        float y = p[1] + a * p[4] + b * p[7];
                        float z = p[2] + a * p[5] + b * p[8];
                        glTexCoord2f((x + z) / 12, (y + z) / 12);
                        glVertex3f(x, y, z);
                    }
            glEnd();
        }
    }

    void beam(GLUquadric* quad, float x0, float y0, float z0, float x1, float y1, float z1, float r0, float r1) {
        float dx = x1 - x0, dy = y1 - y0, dz = z1 - z0;
        float len = sqrtf(dx * dx + dy * dy + dz * dz);
        if (len < 0.001f) return;
        glPushMatrix();
        glTranslatef(x0, y0, z0);
        float angle = acosf(dz / len) * 180 / PI;
        if (fabsf(dx) + fabsf(dy) < 0.001f) glRotatef(dz < 0 ? 180.0f : 0.0f, 1, 0, 0);
        else glRotatef(angle, -dy, dx, 0);
        gluCylinder(quad, r0, r1, len, 10, (int)(len / 4) + 1);
        gluDisk(quad, 0, r0, 10, 1);
        glTranslatef(0, 0, len);
        gluDisk(quad, 0, r1, 10, 1);
        glPopMatrix();
    }

    void rope(float x0, float y0, float z0, float x1, float y1, float z1, float sag) {
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= 12; i++) {
            float t = i / 12.0f;
            glVertex3f(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t - sag * sinf(t * PI), z0 + (z1 - z0) * t);
        }
        glEnd();
    }

    void torus(float R, float r) {
        for (int i = 0; i < 12; i++) {
            glBegin(GL_QUAD_STRIP);
            for (int j = 0; j <= 6; j++) {
                float b = j * 2 * PI / 6;
                for (int k = 0; k <= 1; k++) {
                    float a = (i + k) * 2 * PI / 12;
                    glNormal3f(cosf(b) * cosf(a), cosf(b) * sinf(a), sinf(b));
                    glVertex3f((R + r * cosf(b)) * cosf(a), (R + r * cosf(b)) * sinf(a), r * sinf(b));
                }
            }
            glEnd();
        }
    }
}