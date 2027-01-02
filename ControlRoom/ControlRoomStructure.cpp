#include "ControlRoomStructure.h"
#include "ControlRoomCommon.h"
#include "ControlRoomTextures.h"
#include <cmath>

namespace CRStructure {
    using namespace CR;
    using namespace CRTextures;

    // رسم زاوية مشطوفة واحدة من زوايا الغرفة الثمانية
    static void drawCorner(float x, float z, float angle) {
        const PointXZ corner[] = {
            { -1, 0 },{ 0, 0 },{ 6, -6 },{ 6, -7 },{ 5, -7 },{ -1, -1 }
        };
        glPushMatrix();
        glTranslatef(x, 0, z);
        glRotatef(angle, 0, 1, 0);
        steel();
        drawPrism(corner, 6, floorY, 15);
        glPopMatrix();
    }

    // رسم فتحة نافذة مع إطارها السفلي والعلوي
    static void drawWindowBay(float left, float right, float sill, float z) {
        metal();
        drawBox(left, right, floorY, sill - 0.35f, z - 1, z);
        drawBox(left, right, 11.35f, 15, z - 1, z);
        steel();
        drawBox(left, right, sill - 0.35f, sill, z - 1.15f, z + 0.15f);
        drawBox(left, right, 11, 11.35f, z - 1.15f, z + 0.15f);
    }

    // رسم إطار البوابة التي يركب فيها الباب المنزلق
    static void drawPortal(float z, float wallTop) {
        metal();
        drawBox(-12, -6, floorY, wallTop, z - 1, z);
        drawBox(6, 12, floorY, wallTop, z - 1, z);
        drawBox(-6, 6, 10, wallTop, z - 1, z);

        steel();
        drawBox(-6, -doorHalfWidth, floorY, 10, z - 1.25f, z + 0.25f);
        drawBox(doorHalfWidth, 6, floorY, 10, z - 1.25f, z + 0.25f);
        drawBox(-doorHalfWidth, doorHalfWidth, doorHeight, 9.6f, z - 1.25f, z + 0.25f);
        drawBox(-doorHalfWidth, doorHalfWidth, 9.85f, 10, z - 1.25f, z + 0.25f);
        trim();
        drawBox(-doorHalfWidth, doorHalfWidth, 9.6f, 9.85f, z - 1.30f, z + 0.30f);
    }

    static void drawSideWall(bool rightSide) {
        glPushMatrix();
        glRotatef(rightSide ? 90.0f : -90.0f, 0, 1, 0);
        steel();
        drawBox(-17, -16, floorY, 15, 31, 32);
        drawBox(16, 17, floorY, 15, 31, 32);

        if (rightSide) {
            drawBox(-8, -4, floorY, 15, 31, 32);
            drawBox(4, 8, floorY, 15, 31, 32);
            drawWindowBay(-16, -8, 3, 32);
            drawWindowBay(-4, 4, 4, 32);
            drawWindowBay(8, 16, 3, 32);
        }
        else {
            metal();
            drawBox(-9, 9, floorY, 15, 31, 32);
            drawWindowBay(-16, -9, 3, 32);
            drawWindowBay(9, 16, 3, 32);
        }
        glPopMatrix();
    }

    // رسم النافذة الدائرية (Porthole) على جانب حجرة الضغط
    static void drawPorthole() {
        const int steps = 32;
        const float radius = 1.85f;
        const float turn = 6.2831853f;
        steel();

        for (int side = -1; side <= 1; side += 2) {
            glNormal3f(0, 0, float(side));
            glBegin(GL_QUAD_STRIP);
            for (int i = 0; i <= steps; ++i) {
                float angle = side * turn * i / steps;
                float x = std::cos(angle), y = std::sin(angle);
                float edge = 2.5f / std::fmax(std::fabs(x), std::fabs(y));
                glTexCoord2f(side * radius * x / tileSize, (5.5f + radius * y) / tileSize);
                glVertex3f(radius * x, radius * y, side * 0.5f);
                glTexCoord2f(side * edge * x / tileSize, (5.5f + edge * y) / tileSize);
                glVertex3f(edge * x, edge * y, side * 0.5f);
            }
            glEnd();
        }

        trim();
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= steps; ++i) {
            float angle = turn * i / steps;
            float x = std::cos(angle), y = std::sin(angle);
            glNormal3f(-x, -y, 0);
            float u = radius * angle / tileSize;
            glTexCoord2f(u, 0);
            glVertex3f(radius * x, radius * y, -0.5f);
            glTexCoord2f(u, 1 / tileSize);
            glVertex3f(radius * x, radius * y, 0.5f);
        }
        glEnd();
    }

    static void drawAirlockSide(float x, float angle) {
        glPushMatrix();
        glTranslatef(x, 0, 31.5f);
        glRotatef(angle, 0, 1, 0);
        metal();
        drawBox(-7.5f, -2.5f, floorY, 11, -0.5f, 0.5f);
        drawBox(2.5f, 7.5f, floorY, 11, -0.5f, 0.5f);
        drawBox(-2.5f, 2.5f, floorY, 3, -0.5f, 0.5f);
        drawBox(-2.5f, 2.5f, 8, 11, -0.5f, 0.5f);
        glTranslatef(0, 5.5f, 0);
        drawPorthole();
        glPopMatrix();
    }

    void drawRoom(int deckTex, int hullTex, float innerDoorZ) {
        useTexture(deckTex);
        glColor3f(0.42f, 0.54f, 0.60f);
        drawPrism(roomPlan, 8, 0, floorY);

        useTexture(hullTex);
        metal();
        drawBox(-25, 25, floorY, 15, -24, -23);
        drawPortal(innerDoorZ, 15);
        drawWindowBay(-23, -12, 3, 24);
        drawWindowBay(12, 23, 3, 24);
        steel();
        drawBox(-25, -23, floorY, 15, 23, 24);
        drawBox(23, 25, floorY, 15, 23, 24);

        drawSideWall(false);
        drawSideWall(true);
        drawCorner(26, 24, 0);
        drawCorner(32, -18, 90);
        drawCorner(-26, -24, 180);
        drawCorner(-32, 18, 270);

        steel();
        drawPrism(roomPlan, 8, 15, 16);
        glDisable(GL_TEXTURE_2D);
    }

    void drawAirlock(int deckTex, int hullTex, float outerDoorZ) {
        useTexture(deckTex);
        glColor3f(0.42f, 0.54f, 0.60f);
        drawBox(-12, 12, 0, floorY, 24, 40);
        useTexture(hullTex);
        drawAirlockSide(-11.5f, -90);
        drawAirlockSide(11.5f, 90);
        drawPortal(outerDoorZ, 11);
        steel();
        drawBox(-12, 12, 11, 12, 24, 40);

        steel();
        useTexture(deckTex);
        drawBox(-8, 8, 0, floorY, 40, 48);
        glDisable(GL_TEXTURE_2D);
        trim();
        drawBox(-5.3f, -5, floorY, floorY + 0.03f, 40, 48);
        drawBox(5, 5.3f, floorY, floorY + 0.03f, 40, 48);
    }
}
