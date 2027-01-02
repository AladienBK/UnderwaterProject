#include "BioDomeMarine.h"
#include <cmath>

using namespace BDCommon;

namespace BDMarine {

    void drawCeilingLamp(GLUquadric* quadric, bool internalLightOn) {
        GLfloat noEmission[] = { 0.0f, 0.0f, 0.0f, 1.0f };
        GLfloat lampEmission[] = { 0.55f, 0.90f, 1.0f, 1.0f };

        glPushMatrix();
        glTranslatef(0.0f, BASE_HEIGHT + DOME_RADIUS - 1.2f, 0.0f);
        if (internalLightOn) {
            glMaterialfv(GL_FRONT, GL_EMISSION, lampEmission);
            glColor3f(0.75f, 0.96f, 1.0f);
        }
        else {
            glColor3f(0.25f, 0.30f, 0.35f);
        }
        gluSphere(quadric, 1.8f, 16, 12);
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);
        glPopMatrix();
    }

    void drawCorals(GLUquadric* quadric, const BioCoral corals[], int count, float animTime) {
        for (int i = 0; i < count; i++) {
            const BioCoral& c = corals[i];
            float baseY = (i < 6) ? 1.9f : 0.35f;

            glPushMatrix();
            glTranslatef(c.x, baseY, c.z);
            glRotatef(c.rotY, 0.0f, 1.0f, 0.0f);
            glColor3f(c.r, c.g, c.b);

            glPushMatrix();
            glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
            gluCylinder(quadric, 0.32f * c.scale, 0.16f * c.scale, 1.5f * c.scale, 8, 1);
            glPopMatrix();

            float branchRotZ[3] = { 32.0f, -30.0f, 25.0f };
            float branchRotY[3] = { 0.0f, 120.0f, 240.0f };
            for (int b = 0; b < 3; b++) {
                glPushMatrix();
                glTranslatef(0.0f, 0.8f * c.scale, 0.0f);
                glRotatef(branchRotY[b], 0.0f, 1.0f, 0.0f);
                glRotatef(branchRotZ[b], 0.0f, 0.0f, 1.0f);
                glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
                gluCylinder(quadric, 0.18f * c.scale, 0.08f * c.scale, 1.2f * c.scale, 8, 1);
                glTranslatef(0.0f, 0.0f, 1.2f * c.scale);
                gluSphere(quadric, 0.14f * c.scale, 8, 6);
                glPopMatrix();
            }
            glPopMatrix();
        }

        const int numExtras = 18;
        for (int i = 0; i < numExtras; i++) {
            float deg = 115.0f + (i * 310.0f / numExtras);
            float a = deg * PI / 180.0f;
            float dist = 47.0f + (i % 3) * 3.0f;
            float x = cosf(a) * dist;
            float z = sinf(a) * dist;

            glPushMatrix();
            glTranslatef(x, 0.45f + (i % 2) * 0.25f, z);
            glRotatef(i * 33.0f, 0.2f, 1.0f, 0.1f);
            glColor3f(0.28f + (i % 3) * 0.04f, 0.31f + (i % 2) * 0.03f, 0.35f);
            gluSphere(quadric, 0.85f + (i % 3) * 0.35f, 8, 6);
            glPopMatrix();

            glPushMatrix();
            glTranslatef(x + 0.9f, 0.30f, z - 0.6f);
            glColor3f(0.09f, 0.45f + (i % 3) * 0.07f, 0.22f);
            drawBox(1.3f, 0.28f, 1.1f);
            glPopMatrix();

            glPushMatrix();
            glTranslatef(x - 0.8f, 0.25f, z + 0.7f);
            glColor3f(0.11f, 0.62f, 0.32f);
            float sway = sinf(animTime * 1.6f + i * 0.8f) * 0.35f;
            glBegin(GL_TRIANGLES);
            glNormal3f(0.0f, 0.0f, 1.0f);
            glVertex3f(-0.25f, 0.0f, 0.0f);
            glVertex3f(0.25f, 0.0f, 0.0f);
            glVertex3f(sway, 2.8f + (i % 3) * 0.9f, 0.0f);
            glEnd();
            glPopMatrix();

            if (i % 3 == 0) {
                glPushMatrix();
                glTranslatef(x * 0.96f, 0.34f, z * 0.96f);
                glRotatef(i * 47.0f, 0.0f, 1.0f, 0.0f);
                glColor3f(0.96f, 0.42f, 0.18f);
                for (int arm = 0; arm < 5; arm++) {
                    glPushMatrix();
                    glRotatef(arm * 72.0f, 0.0f, 1.0f, 0.0f);
                    glTranslatef(0.0f, 0.0f, 0.45f);
                    drawBox(0.24f, 0.12f, 0.85f);
                    glPopMatrix();
                }
                glPopMatrix();
            }
        }
    }

    void drawSeaweeds(const BioSeaweed seaweeds[], int count, float animTime) {
        const int segs = 5;
        for (int i = 0; i < count; i++) {
            const BioSeaweed& sw = seaweeds[i];
            float baseY = (i < 12) ? 1.9f : 0.32f;
            float segH = sw.height / segs;

            glPushMatrix();
            glTranslatef(sw.x, baseY, sw.z);
            glColor3f(sw.r, sw.g, sw.b);

            for (int blade = 0; blade < 2; blade++) {
                glPushMatrix();
                glRotatef(blade * 90.0f + i * 23.0f, 0.0f, 1.0f, 0.0f);
                glBegin(GL_QUAD_STRIP);
                glNormal3f(0.0f, 0.0f, 1.0f);
                for (int s = 0; s <= segs; s++) {
                    float frac = (float)s / segs;
                    float sway = sinf(animTime * 1.6f + sw.phase + frac * 1.8f) * 0.55f * frac;
                    float w = sw.width * (1.0f - frac * 0.75f);
                    float y = s * segH;
                    glVertex3f(sway - w * 0.5f, y, 0.0f);
                    glVertex3f(sway + w * 0.5f, y, 0.0f);
                }
                glEnd();
                glPopMatrix();
            }
            glPopMatrix();
        }
    }

    void drawSingleFish(GLUquadric* quadric, const BioFish& f, float animTime) {
        float x, z, dx, dz;
        float t = f.angle;

        if (f.isFigureEight) {
            x = f.radiusX * sinf(t);
            z = f.radiusZ * sinf(t) * cosf(t);
            dx = f.radiusX * cosf(t);
            dz = f.radiusZ * (cosf(t) * cosf(t) - sinf(t) * sinf(t));
        }
        else {
            x = f.radiusX * cosf(t);
            z = f.radiusZ * sinf(t);
            float dir = (f.speed >= 0.0f) ? 1.0f : -1.0f;
            dx = -f.radiusX * sinf(t) * dir;
            dz = f.radiusZ * cosf(t) * dir;
        }

        float y = f.heightY + sinf(animTime * 1.4f + f.tailPhase) * 0.45f;
        float headingDeg = atan2f(dx, dz) * 180.0f / PI;
        float tailWag = sinf(animTime * 6.5f + f.tailPhase) * 22.0f;
        float s = f.scale;

        glPushMatrix();
        glTranslatef(x, y, z);
        glRotatef(headingDeg, 0.0f, 1.0f, 0.0f);

        glColor3f(f.r, f.g, f.b);
        glBegin(GL_TRIANGLES);
        glNormal3f(0.6f, 0.5f, 0.5f);   glVertex3f(0.0f, 0.0f, 1.2f * s); glVertex3f(0.0f, 0.45f * s, 0.1f * s); glVertex3f(0.32f * s, 0.0f, 0.1f * s);
        glNormal3f(-0.6f, 0.5f, 0.5f);  glVertex3f(0.0f, 0.0f, 1.2f * s); glVertex3f(-0.32f * s, 0.0f, 0.1f * s); glVertex3f(0.0f, 0.45f * s, 0.1f * s);
        glNormal3f(0.6f, -0.5f, 0.5f);  glVertex3f(0.0f, 0.0f, 1.2f * s); glVertex3f(0.32f * s, 0.0f, 0.1f * s); glVertex3f(0.0f, -0.40f * s, 0.1f * s);
        glNormal3f(-0.6f, -0.5f, 0.5f); glVertex3f(0.0f, 0.0f, 1.2f * s); glVertex3f(0.0f, -0.40f * s, 0.1f * s); glVertex3f(-0.32f * s, 0.0f, 0.1f * s);

        glNormal3f(0.6f, 0.5f, -0.5f);   glVertex3f(0.0f, 0.0f, -1.1f * s); glVertex3f(0.32f * s, 0.0f, 0.1f * s); glVertex3f(0.0f, 0.45f * s, 0.1f * s);
        glNormal3f(-0.6f, 0.5f, -0.5f);  glVertex3f(0.0f, 0.0f, -1.1f * s); glVertex3f(0.0f, 0.45f * s, 0.1f * s); glVertex3f(-0.32f * s, 0.0f, 0.1f * s);
        glNormal3f(0.6f, -0.5f, -0.5f);  glVertex3f(0.0f, 0.0f, -1.1f * s); glVertex3f(0.0f, -0.40f * s, 0.1f * s); glVertex3f(0.32f * s, 0.0f, 0.1f * s);
        glNormal3f(-0.6f, -0.5f, -0.5f); glVertex3f(0.0f, 0.0f, -1.1f * s); glVertex3f(-0.32f * s, 0.0f, 0.1f * s); glVertex3f(0.0f, -0.40f * s, 0.1f * s);

        glColor3f(f.r * 0.8f, f.g * 0.8f, f.b * 0.8f);
        glNormal3f(1.0f, 0.0f, 0.0f);
        glVertex3f(0.0f, 0.42f * s, 0.30f * s);
        glVertex3f(0.0f, 0.85f * s, -0.25f * s);
        glVertex3f(0.0f, 0.25f * s, -0.55f * s);
        glEnd();

        glPushMatrix();
        glTranslatef(0.0f, 0.0f, -1.05f * s);
        glRotatef(tailWag, 0.0f, 1.0f, 0.0f);
        glColor3f(f.r * 0.85f, f.g * 0.85f, f.b * 0.85f);
        glBegin(GL_TRIANGLES);
        glNormal3f(1.0f, 0.0f, 0.0f);
        glVertex3f(0.0f, 0.0f, 0.0f);
        glVertex3f(0.0f, 0.50f * s, -0.75f * s);
        glVertex3f(0.0f, -0.50f * s, -0.75f * s);
        glEnd();
        glPopMatrix();

        glColor3f(0.05f, 0.05f, 0.08f);
        glPushMatrix(); glTranslatef(0.16f * s, 0.12f * s, 0.72f * s);  gluSphere(quadric, 0.07f * s, 6, 6); glPopMatrix();
        glPushMatrix(); glTranslatef(-0.16f * s, 0.12f * s, 0.72f * s); gluSphere(quadric, 0.07f * s, 6, 6); glPopMatrix();
        glPopMatrix();
    }

    void drawAllFish(GLUquadric* quadric, const BioFish fishes[], int count, float animTime) {
        for (int i = 0; i < count; i++) {
            drawSingleFish(quadric, fishes[i], animTime);
        }
    }

    void drawBubbles(GLUquadric* quadric, const BioBubble bubbles[], int count, float animTime) {
        glColor4f(0.75f, 0.94f, 1.0f, 0.45f);
        for (int i = 0; i < count; i++) {
            const BioBubble& b = bubbles[i];
            float wx = sinf(animTime * 2.2f + b.wobblePhase) * 0.28f;
            float wz = cosf(animTime * 1.9f + b.wobblePhase) * 0.28f;

            glPushMatrix();
            glTranslatef(b.baseX + wx, b.y, b.baseZ + wz);
            gluSphere(quadric, b.radius, 6, 4); // دقة مخففة للأداء
            glPopMatrix();
        }

        // قناديل البحر الصغيرة الشفافة
        for (int j = 0; j < 4; j++) {
            float ang = animTime * 0.18f + j * (PI * 0.5f) + 2.2f;
            float jx = cosf(ang) * (49.0f + (j % 2) * 4.0f);
            float jz = sinf(ang) * (49.0f + (j % 2) * 4.0f);
            float jy = 14.0f + sinf(animTime * 1.2f + j) * 1.4f + (j % 2) * 3.5f;

            glPushMatrix();
            glTranslatef(jx, jy, jz);
            glColor4f(0.90f, 0.55f, 0.98f, 0.42f);
            gluSphere(quadric, 0.95f, 10, 8);
            glColor4f(0.85f, 0.75f, 1.0f, 0.35f);
            for (int t = 0; t < 4; t++) {
                float ta = t * (PI * 0.5f);
                glPushMatrix();
                glTranslatef(cosf(ta) * 0.38f, -1.1f, sinf(ta) * 0.38f);
                drawBox(0.08f, 1.8f + sinf(animTime * 2.5f + t) * 0.2f, 0.08f);
                glPopMatrix();
            }
            glPopMatrix();
        }
    }

    void drawSpecimenJarsGlass(GLUquadric* quadric) {
        float tableCoords[4][3] = {
            { -24.0f,   0.0f,  90.0f },
            { 24.0f,   0.0f, -90.0f },
            { -15.0f, -24.0f,   0.0f },
            { 15.0f, -24.0f,   0.0f }
        };

        for (int t = 0; t < 4; t++) {
            glPushMatrix();
            glTranslatef(tableCoords[t][0], 0.12f, tableCoords[t][1]);
            glRotatef(tableCoords[t][2], 0.0f, 1.0f, 0.0f);
            glTranslatef(2.5f, 2.55f, 0.0f);

            for (int j = -1; j <= 1; j++) {
                glPushMatrix();
                glTranslatef(j * 0.52f, 0.0f, 0.0f);
                glColor4f(0.2f + (j + 1) * 0.3f, 0.85f, 0.65f, 0.55f);
                glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
                gluCylinder(quadric, 0.15f, 0.15f, 0.55f, 10, 1);
                glColor4f(0.75f, 0.92f, 1.0f, 0.35f);
                gluCylinder(quadric, 0.19f, 0.19f, 0.90f, 10, 1);
                glPopMatrix();
            }
            glPopMatrix();
        }
    }

    void drawCentralTankGlass(GLUquadric* quadric) {
        glColor4f(0.35f, 0.82f, 0.95f, 0.28f);
        glPushMatrix();
        glTranslatef(0.0f, 1.9f, 0.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(quadric, 6.45f, 6.45f, 11.1f, 32, 1);
        glPopMatrix();
    }

    void drawSlidingDoorGlass(float doorProgress) {
        float slideOffset = doorProgress * 6.2f;
        float doorZ = 43.5f;

        glColor4f(0.45f, 0.85f, 0.98f, 0.34f);
        glPushMatrix(); glTranslatef(-3.4f - slideOffset, 5.4f, doorZ); drawBox(6.0f, 9.6f, 0.12f); glPopMatrix();
        glPushMatrix(); glTranslatef(3.4f + slideOffset, 5.4f, doorZ); drawBox(6.0f, 9.6f, 0.12f); glPopMatrix();
    }

    void drawGlassDome() {
        const int slices = 36;
        const int stacks = 18;

        GLfloat glassSpec[] = { 0.9f, 0.95f, 1.0f, 1.0f };
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, glassSpec);
        glMateriali(GL_FRONT_AND_BACK, GL_SHININESS, 96);
        glColor4f(0.48f, 0.84f, 0.96f, 0.24f);

        for (int i = 0; i < stacks; i++) {
            float phi1 = (float)i * (PI * 0.5f) / stacks;
            float phi2 = (float)(i + 1) * (PI * 0.5f) / stacks;

            float y1 = BASE_HEIGHT + DOME_RADIUS * sinf(phi1);
            float y2 = BASE_HEIGHT + DOME_RADIUS * sinf(phi2);
            float r1 = DOME_RADIUS * cosf(phi1);
            float r2 = DOME_RADIUS * cosf(phi2);

            glBegin(GL_QUADS);
            for (int j = 0; j < slices; j++) {
                if (i < 2 && (j == 8 || j == 9)) continue;

                float th1 = (float)j * 2.0f * PI / slices;
                float th2 = (float)(j + 1) * 2.0f * PI / slices;

                float c1 = cosf(th1), s1 = sinf(th1);
                float c2 = cosf(th2), s2 = sinf(th2);

                glNormal3f(c1 * cosf(phi1), sinf(phi1), s1 * cosf(phi1)); glVertex3f(c1 * r1, y1, s1 * r1);
                glNormal3f(c1 * cosf(phi2), sinf(phi2), s1 * cosf(phi2)); glVertex3f(c1 * r2, y2, s1 * r2);
                glNormal3f(c2 * cosf(phi2), sinf(phi2), s2 * cosf(phi2)); glVertex3f(c2 * r2, y2, s2 * r2);
                glNormal3f(c2 * cosf(phi1), sinf(phi1), s2 * cosf(phi1)); glVertex3f(c2 * r1, y1, s2 * r1);
            }
            glEnd();
        }
    }

}