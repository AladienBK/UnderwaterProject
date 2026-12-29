#include "Moon.h"

namespace EnvMoon {

    void draw(bool fogEnabled) {
        glPushMatrix();
        glDisable(GL_LIGHTING);
        glDisable(GL_FOG);
        glTranslatef(60.0f, 235.0f, -320.0f);

        GLUquadric* quad = gluNewQuadric();
        glColor3f(0.95f, 0.97f, 1.0f);
        gluSphere(quad, 24.0, 20, 16);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.75f, 0.85f, 1.0f, 0.22f);
        gluSphere(quad, 44.0, 20, 16);
        glDisable(GL_BLEND);

        gluDeleteQuadric(quad);
        if (fogEnabled) glEnable(GL_FOG);
        glEnable(GL_LIGHTING);
        glPopMatrix();
    }

}