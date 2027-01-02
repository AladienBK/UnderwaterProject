#include "BioDomeCommon.h"

namespace BDCommon {
    const float PI = 3.14159265f;
    const float WORLD_OFFSET_X = 120.0f;
    const float WORLD_OFFSET_Y = 0.0f;
    const float WORLD_OFFSET_Z = -110.0f;
    const float DOME_RADIUS = 42.0f;
    const float BASE_HEIGHT = 4.0f;

    void drawBox(float w, float h, float d, bool useTex, float repX, float repY) {
        float hx = w * 0.5f, hy = h * 0.5f, hz = d * 0.5f;
        glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f);
        if (useTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy, hz);
        if (useTex) glTexCoord2f(repX, 0.0f); glVertex3f(hx, -hy, hz);
        if (useTex) glTexCoord2f(repX, repY); glVertex3f(hx, hy, hz);
        if (useTex) glTexCoord2f(0.0f, repY); glVertex3f(-hx, hy, hz);

        glNormal3f(0.0f, 0.0f, -1.0f);
        if (useTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(hx, -hy, -hz);
        if (useTex) glTexCoord2f(repX, 0.0f); glVertex3f(-hx, -hy, -hz);
        if (useTex) glTexCoord2f(repX, repY); glVertex3f(-hx, hy, -hz);
        if (useTex) glTexCoord2f(0.0f, repY); glVertex3f(hx, hy, -hz);

        glNormal3f(1.0f, 0.0f, 0.0f);
        if (useTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(hx, -hy, hz);
        if (useTex) glTexCoord2f(repX, 0.0f); glVertex3f(hx, -hy, -hz);
        if (useTex) glTexCoord2f(repX, repY); glVertex3f(hx, hy, -hz);
        if (useTex) glTexCoord2f(0.0f, repY); glVertex3f(hx, hy, hz);

        glNormal3f(-1.0f, 0.0f, 0.0f);
        if (useTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy, -hz);
        if (useTex) glTexCoord2f(repX, 0.0f); glVertex3f(-hx, -hy, hz);
        if (useTex) glTexCoord2f(repX, repY); glVertex3f(-hx, hy, hz);
        if (useTex) glTexCoord2f(0.0f, repY); glVertex3f(-hx, hy, -hz);

        glNormal3f(0.0f, 1.0f, 0.0f);
        if (useTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, hy, hz);
        if (useTex) glTexCoord2f(repX, 0.0f); glVertex3f(hx, hy, hz);
        if (useTex) glTexCoord2f(repX, repY); glVertex3f(hx, hy, -hz);
        if (useTex) glTexCoord2f(0.0f, repY); glVertex3f(-hx, hy, -hz);

        glNormal3f(0.0f, -1.0f, 0.0f);
        if (useTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy, -hz);
        if (useTex) glTexCoord2f(repX, 0.0f); glVertex3f(hx, -hy, -hz);
        if (useTex) glTexCoord2f(repX, repY); glVertex3f(hx, -hy, hz);
        if (useTex) glTexCoord2f(0.0f, repY); glVertex3f(-hx, -hy, hz);
        glEnd();
    }
}