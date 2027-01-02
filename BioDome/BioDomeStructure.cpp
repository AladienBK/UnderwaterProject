#include "BioDomeStructure.h"
#include "BioDomeCommon.h"
#include <cmath>

using namespace BDCommon;

namespace BDStructure {

    void drawFloorAndBase(GLuint texFloor, GLuint texMetal) {
        const int slices = 36;
        const float outerPlatformR = DOME_RADIUS;
        const float floorY = 0.12f;

        bool hasFloorTex = (texFloor != 0);
        if (hasFloorTex) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, texFloor);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            glColor3f(1.0f, 1.0f, 1.0f);
        }
        else {
            glColor3f(0.26f, 0.32f, 0.38f);
        }

        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0.0f, 1.0f, 0.0f);
        if (hasFloorTex) glTexCoord2f(0.0f, 0.0f);
        glVertex3f(0.0f, floorY, 0.0f);
        for (int i = 0; i <= slices; i++) {
            float a = (float)i * 2.0f * PI / slices;
            float x = cosf(a) * outerPlatformR;
            float z = sinf(a) * outerPlatformR;
            if (hasFloorTex) glTexCoord2f(cosf(a) * 6.0f, sinf(a) * 6.0f);
            glVertex3f(x, floorY, z);
        }
        glEnd();

        if (hasFloorTex) glDisable(GL_TEXTURE_2D);

        const float rOut = DOME_RADIUS;
        const float rIn = DOME_RADIUS - 1.5f;

        bool hasMetalTex = (texMetal != 0);
        if (hasMetalTex) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, texMetal);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            glColor3f(0.85f, 0.90f, 0.95f);
        }
        else {
            glColor3f(0.32f, 0.38f, 0.44f);
        }

        for (int i = 0; i < slices; i++) {
            if (i == 8 || i == 9) continue;

            float a1 = (float)i * 2.0f * PI / slices;
            float a2 = (float)(i + 1) * 2.0f * PI / slices;

            float c1 = cosf(a1), s1 = sinf(a1);
            float c2 = cosf(a2), s2 = sinf(a2);

            glBegin(GL_QUADS);
            glNormal3f(c1, 0.0f, s1);
            if (hasMetalTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(c1 * rOut, 0.0f, s1 * rOut);
            if (hasMetalTex) glTexCoord2f(0.0f, 1.0f); glVertex3f(c1 * rOut, BASE_HEIGHT, s1 * rOut);
            glNormal3f(c2, 0.0f, s2);
            if (hasMetalTex) glTexCoord2f(1.0f, 1.0f); glVertex3f(c2 * rOut, BASE_HEIGHT, s2 * rOut);
            if (hasMetalTex) glTexCoord2f(1.0f, 0.0f); glVertex3f(c2 * rOut, 0.0f, s2 * rOut);

            glNormal3f(-c1, 0.0f, -s1);
            if (hasMetalTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(c1 * rIn, 0.0f, s1 * rIn);
            glNormal3f(-c2, 0.0f, -s2);
            if (hasMetalTex) glTexCoord2f(1.0f, 0.0f); glVertex3f(c2 * rIn, 0.0f, s2 * rIn);
            if (hasMetalTex) glTexCoord2f(1.0f, 1.0f); glVertex3f(c2 * rIn, BASE_HEIGHT, s2 * rIn);
            glNormal3f(-c1, 0.0f, -s1);
            if (hasMetalTex) glTexCoord2f(0.0f, 1.0f); glVertex3f(c1 * rIn, BASE_HEIGHT, s1 * rIn);

            glNormal3f(0.0f, 1.0f, 0.0f);
            if (hasMetalTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(c1 * rOut, BASE_HEIGHT, s1 * rOut);
            if (hasMetalTex) glTexCoord2f(0.0f, 1.0f); glVertex3f(c1 * rIn, BASE_HEIGHT, s1 * rIn);
            if (hasMetalTex) glTexCoord2f(1.0f, 1.0f); glVertex3f(c2 * rIn, BASE_HEIGHT, s2 * rIn);
            if (hasMetalTex) glTexCoord2f(1.0f, 0.0f); glVertex3f(c2 * rOut, BASE_HEIGHT, s2 * rOut);
            glEnd();
        }

        if (hasMetalTex) glDisable(GL_TEXTURE_2D);

       
    }

    void drawMetalFrame(GLUquadric* quadric) {
        GLfloat metalSpec[] = { 0.7f, 0.75f, 0.8f, 1.0f };
        glMaterialfv(GL_FRONT, GL_SPECULAR, metalSpec);
        glMateriali(GL_FRONT, GL_SHININESS, 64);
        glColor3f(0.40f, 0.47f, 0.54f);

        const int numArches = 8;
        const int segments = 18;
        const float ribRadius = DOME_RADIUS + 0.25f;
        const float halfWidth = 0.45f;

        for (int k = 0; k < numArches; k++) {
            glPushMatrix();
            glRotatef(-(22.5f + k * 45.0f), 0.0f, 1.0f, 0.0f);
            glBegin(GL_QUAD_STRIP);
            for (int s = 0; s <= segments; s++) {
                float phi = (float)s * (PI * 0.5f) / segments;
                float x = ribRadius * cosf(phi);
                float y = BASE_HEIGHT + ribRadius * sinf(phi);
                glNormal3f(cosf(phi), sinf(phi), 0.0f);
                glVertex3f(x, y, -halfWidth);
                glVertex3f(x, y, halfWidth);
            }
            glEnd();
            glTranslatef(ribRadius - 0.1f, BASE_HEIGHT * 0.5f, 0.0f);
            drawBox(0.9f, BASE_HEIGHT, halfWidth * 2.0f);
            glPopMatrix();
        }

        float ringAnglesDeg[3] = { 18.0f, 45.0f, 72.0f };
        const int ringSlices = 36;
        for (int r = 0; r < 3; r++) {
            float phi = ringAnglesDeg[r] * PI / 180.0f;
            float ringR = (DOME_RADIUS + 0.2f) * cosf(phi);
            float yBottom = BASE_HEIGHT + (DOME_RADIUS + 0.2f) * sinf(phi) - 0.35f;
            float yTop = yBottom + 0.70f;

            glBegin(GL_QUAD_STRIP);
            for (int i = 0; i <= ringSlices; i++) {
                float a = (float)i * 2.0f * PI / ringSlices;
                float c = cosf(a), s = sinf(a);
                glNormal3f(c, 0.2f, s);
                glVertex3f(c * ringR, yBottom, s * ringR);
                glVertex3f(c * ringR, yTop, s * ringR);
            }
            glEnd();
        }

        glPushMatrix();
        glTranslatef(0.0f, BASE_HEIGHT + DOME_RADIUS - 0.2f, 0.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(quadric, 3.8f, 3.0f, 1.2f, 24, 1);
        glTranslatef(0.0f, 0.0f, 1.2f);
        gluDisk(quadric, 0.0f, 3.0f, 24, 1);
        glPopMatrix();
    }

    void drawAirlockFrame() {
        glColor3f(0.30f, 0.36f, 0.42f);

        // الجانب الأيسر والأيمن (ارتفاع 11.8 لإغلاق الفراغ العلوي تماماً)
        glPushMatrix(); glTranslatef(-7.8f, 5.9f, 42.8f); drawBox(2.0f, 11.8f, 8.5f); glPopMatrix();
        glPushMatrix(); glTranslatef(7.8f, 5.9f, 42.8f); drawBox(2.0f, 11.8f, 8.5f); glPopMatrix();
        // السقف العلوي (مرفوع ومسمّك ليغطي حافة الزجاج)
        glPushMatrix(); glTranslatef(0.0f, 11.8f, 42.8f); drawBox(17.6f, 2.2f, 8.8f); glPopMatrix();

        glColor3f(0.22f, 0.28f, 0.33f);
        glPushMatrix(); glTranslatef(0.0f, 0.14f, 43.0f); drawBox(13.6f, 0.12f, 8.5f); glPopMatrix();

        // شريط الإضاءة السماوي فوق الباب
        glColor3f(0.15f, 0.85f, 0.95f);
        glPushMatrix(); glTranslatef(0.0f, 11.8f, 47.3f); drawBox(10.0f, 0.45f, 0.15f); glPopMatrix();
    }

    void drawCentralTankOpaque(GLUquadric* quadric) {
        glColor3f(0.28f, 0.35f, 0.42f);
        glPushMatrix();
        glTranslatef(0.0f, 0.12f, 0.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(quadric, 6.8f, 6.6f, 1.8f, 32, 1);
        glTranslatef(0.0f, 0.0f, 1.8f);
        glColor3f(0.55f, 0.48f, 0.34f);
        gluDisk(quadric, 0.0f, 6.5f, 32, 1);
        glPopMatrix();

        glColor3f(0.28f, 0.35f, 0.42f);
        glPushMatrix();
        glTranslatef(0.0f, 13.0f, 0.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(quadric, 6.7f, 6.3f, 1.2f, 32, 1);
        gluDisk(quadric, 0.0f, 6.7f, 32, 1);
        glTranslatef(0.0f, 0.0f, 1.2f);
        gluDisk(quadric, 0.0f, 6.3f, 32, 1);
        glPopMatrix();

        glColor3f(0.45f, 0.52f, 0.58f);
        for (int i = 0; i < 4; i++) {
            float a = (45.0f + i * 90.0f) * PI / 180.0f;
            glPushMatrix();
            glTranslatef(cosf(a) * 6.55f, 1.8f, sinf(a) * 6.55f);
            glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
            gluCylinder(quadric, 0.25f, 0.25f, 11.3f, 12, 1);
            glPopMatrix();
        }
    }

    void drawLabTable(GLUquadric* quadric, GLuint texScreen, float x, float z, float rotY) {
        glPushMatrix();
        glTranslatef(x, 0.12f, z);
        glRotatef(rotY, 0.0f, 1.0f, 0.0f);

        glColor3f(0.75f, 0.80f, 0.84f);
        glPushMatrix(); glTranslatef(0.0f, 2.3f, 0.0f); drawBox(8.0f, 0.28f, 3.6f); glPopMatrix();

        glColor3f(0.25f, 0.30f, 0.36f);
        float legX[2] = { -3.5f, 3.5f };
        float legZ[2] = { -1.4f, 1.4f };
        for (int ix = 0; ix < 2; ix++) {
            for (int iz = 0; iz < 2; iz++) {
                glPushMatrix();
                glTranslatef(legX[ix], 1.15f, legZ[iz]);
                drawBox(0.3f, 2.3f, 0.3f);
                glPopMatrix();
            }
        }

        glColor3f(0.35f, 0.42f, 0.48f);
        glPushMatrix(); glTranslatef(0.0f, 0.7f, 0.0f); drawBox(7.0f, 0.15f, 2.8f); glPopMatrix();

        glPushMatrix();
        glTranslatef(-2.2f, 2.45f, -0.5f);
        glColor3f(0.18f, 0.22f, 0.26f);
        drawBox(1.2f, 0.15f, 0.9f);
        glTranslatef(0.0f, 0.55f, -0.1f);
        drawBox(0.25f, 1.0f, 0.25f);
        glTranslatef(0.0f, 0.85f, 0.15f);
        drawBox(2.4f, 1.5f, 0.2f);
        bool hasScreenTex = (texScreen != 0);
        if (hasScreenTex) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, texScreen);
            glColor3f(1.0f, 1.0f, 1.0f);
        }
        else {
            glColor3f(0.10f, 0.65f, 0.80f);
        }
        glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f);
        if (hasScreenTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(-1.05f, -0.60f, 0.12f);
        if (hasScreenTex) glTexCoord2f(1.0f, 0.0f); glVertex3f(1.05f, -0.60f, 0.12f);
        if (hasScreenTex) glTexCoord2f(1.0f, 1.0f); glVertex3f(1.05f, 0.60f, 0.12f);
        if (hasScreenTex) glTexCoord2f(0.0f, 1.0f); glVertex3f(-1.05f, 0.60f, 0.12f);
        glEnd();
        if (hasScreenTex) glDisable(GL_TEXTURE_2D);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(0.4f, 2.45f, 0.2f);
        glColor3f(0.20f, 0.25f, 0.30f);
        drawBox(0.9f, 0.18f, 1.1f);
        glPushMatrix(); glTranslatef(0.0f, 0.65f, -0.35f); drawBox(0.22f, 1.2f, 0.25f); glPopMatrix();
        glPushMatrix(); glTranslatef(0.0f, 0.55f, 0.1f);   drawBox(0.7f, 0.08f, 0.7f); glPopMatrix();
        glColor3f(0.85f, 0.88f, 0.92f);
        glPushMatrix();
        glTranslatef(0.0f, 1.05f, -0.1f);
        glRotatef(-65.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(quadric, 0.12f, 0.10f, 0.85f, 12, 1);
        glPopMatrix();
        glPopMatrix();

        glPushMatrix();
        glTranslatef(2.5f, 2.45f, 0.0f);
        glColor3f(0.32f, 0.38f, 0.45f);
        drawBox(1.8f, 0.16f, 1.0f);
        glPopMatrix();
        glPopMatrix();
    }

    void drawLabTables(GLUquadric* quadric, GLuint texScreen) {
        drawLabTable(quadric, texScreen, -24.0f, 0.0f, 90.0f);
        drawLabTable(quadric, texScreen, 24.0f, 0.0f, -90.0f);
        drawLabTable(quadric, texScreen, -15.0f, -24.0f, 0.0f);
        drawLabTable(quadric, texScreen, 15.0f, -24.0f, 0.0f);
    }

    void drawSlidingDoorOpaque(float doorProgress) {
        float slideOffset = doorProgress * 6.2f;
        float doorZ = 43.5f;

        glColor3f(0.36f, 0.43f, 0.50f);

        // الضلفة اليسرى (ارتفاع كامل 10.4 لإغلاق الفراغ العلوي تماماً)
        glPushMatrix();
        glTranslatef(-3.4f - slideOffset, 5.4f, doorZ);
        glPushMatrix(); glTranslatef(0.0f, 5.0f, 0.0f); drawBox(6.8f, 0.4f, 0.45f); glPopMatrix();
        glPushMatrix(); glTranslatef(0.0f, -5.0f, 0.0f); drawBox(6.8f, 0.4f, 0.45f); glPopMatrix();
        glPushMatrix(); glTranslatef(-3.2f, 0.0f, 0.0f); drawBox(0.4f, 10.4f, 0.45f); glPopMatrix();
        glPushMatrix(); glTranslatef(3.2f, 0.0f, 0.0f); drawBox(0.4f, 10.4f, 0.45f); glPopMatrix();
        glPopMatrix();

        // الضلفة اليمنى (ارتفاع كامل 10.4)
        glPushMatrix();
        glTranslatef(3.4f + slideOffset, 5.4f, doorZ);
        glPushMatrix(); glTranslatef(0.0f, 5.0f, 0.0f); drawBox(6.8f, 0.4f, 0.45f); glPopMatrix();
        glPushMatrix(); glTranslatef(0.0f, -5.0f, 0.0f); drawBox(6.8f, 0.4f, 0.45f); glPopMatrix();
        glPushMatrix(); glTranslatef(-3.2f, 0.0f, 0.0f); drawBox(0.4f, 10.4f, 0.45f); glPopMatrix();
        glPushMatrix(); glTranslatef(3.2f, 0.0f, 0.0f); drawBox(0.4f, 10.4f, 0.45f); glPopMatrix();
        glPopMatrix();
    }

}