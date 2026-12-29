#include "ControlRoomDoors.h"
#include "ControlRoomCommon.h"
#include "ControlRoomTextures.h"

namespace CRDoors {
    using namespace CR;
    using namespace CRTextures;

    float leafOffset(float opening) {
        return 2.5f + 5.2f * opening;
    }

    static void drawLeafFrame(float halfWidth, float bottom, float top, float back, float front) {
        drawBox(-halfWidth, halfWidth, bottom, 4.35f, back, front);
        drawBox(-halfWidth, halfWidth, 6.35f, top, back, front);
        drawBox(-halfWidth, -1.4f, 4.35f, 6.35f, back, front);
        drawBox(1.4f, halfWidth, 4.35f, 6.35f, back, front);
    }

    static void drawLeaf() {
        steel();
        drawLeafFrame(2.5f, floorY, doorHeight, -0.24f, 0.24f);
        for (int face = 0; face < 2; ++face) {
            glPushMatrix();
            glRotatef(180.0f * face, 0, 1, 0);
            metal();
            drawLeafFrame(2.32f, 0.45f, 8.65f, 0.24f, 0.29f);
            steel();
            drawLeafFrame(1.65f, 4.1f, 6.6f, 0.29f, 0.34f);
            for (int i = 0; i < 3; ++i) {
                float y = 1.1f + i * 0.45f;
                drawBox(-1.4f, 1.4f, y, y + 0.18f, 0.29f, 0.36f);
            }
            trim();
            drawBox(-2.32f, 2.32f, 7.6f, 7.95f, 0.29f, 0.35f);
            glPopMatrix();
        }
    }

    static void drawPressureBar(float progress) {
        steel();
        drawBox(-1.85f, 1.85f, 4.2f, 5.2f, 0, 0.12f);
        for (int i = 0; i < 10; ++i) {
            if (progress * 10 >= i + 1) glColor3f(0.15f, 0.95f, 0.84f);
            else glColor3f(0.06f, 0.13f, 0.16f);
            float x = -1.65f + i * 0.34f;
            drawBox(x, x + 0.24f, 4.4f, 5, 0.12f, 0.17f);
        }
    }

    void drawDoor(int serviceTex, float doorZ, float opening, bool isOuterDoor, float pressureProgress) {
        useTexture(serviceTex);
        for (int side = -1; side <= 1; side += 2) {
            glPushMatrix();
            glTranslatef(side * leafOffset(opening), 0, doorZ - 0.5f);
            drawLeaf();
            glPopMatrix();
        }
        glDisable(GL_TEXTURE_2D);

        beginEmission();
        for (int face = 0; face < 2; ++face) {
            glPushMatrix();
            glTranslatef(0, 0, face == 0 ? doorZ : doorZ - 1);
            glRotatef(180.0f * face, 0, 1, 0);

            if (opening >= 1) glColor3f(0.13f, 1.0f, 0.45f);
            else if (opening > 0) glColor3f(1.0f, 0.56f, 0.06f);
            else glColor3f(1.0f, 0.12f, 0.08f);
            drawBox(-5.85f, -5.15f, 5.5f, 6.2f, 0.25f, 0.34f);
            drawBox(5.15f, 5.85f, 5.5f, 6.2f, 0.25f, 0.34f);

            bool facesChamber = isOuterDoor ? face == 1 : face == 0;
            if (facesChamber) {
                glTranslatef(8.25f, 0, 0);
                drawPressureBar(pressureProgress);
            }
            glPopMatrix();
        }
        endEmission();
    }

    void drawValve(float waterLevel) {
        glPushMatrix();
        glTranslatef(-11, 4.7f, 27.1f);
        glRotatef(90, 0, 1, 0);
        steel();
        drawBox(-0.75f, 0.75f, -0.75f, 0.75f, 0, 0.16f);
        drawBox(-0.23f, 0.23f, -0.23f, 0.23f, 0.16f, 0.55f);

        glTranslatef(0, 0, 0.55f);
        glRotatef(450.0f * (1 - waterLevel), 0, 0, 1);
        glColor3f(1, 0.13f, 0.06f);
        for (int i = 0; i < 36; ++i) {
            glPushMatrix();
            glRotatef(i * 10.0f, 0, 0, 1);
            drawBox(-0.115f, 0.115f, 1.05f, 1.27f, -0.1f, 0.1f);
            if (i % 6 == 0)
                drawBox(-0.075f, 0.075f, 0.1f, 1.06f, -0.06f, 0.06f);
            glPopMatrix();
        }
        trim();
        drawBox(-0.14f, 0.14f, 1, 1.30f, 0.1f, 0.43f);
        metal();
        drawBox(-0.2f, 0.2f, -0.2f, 0.2f, -0.1f, 0.15f);
        glPopMatrix();
    }
}