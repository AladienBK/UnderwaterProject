#include "WaterSurface.h"

namespace EnvWaterSurface {

    void draw() {
        glDisable(GL_LIGHTING);
        float s = 1200.0f;
        float waterSurfaceY = 170.0f;

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glBegin(GL_QUADS);
        glColor4f(0.05f, 0.30f, 0.48f, 0.30f);
        glVertex3f(-s, waterSurfaceY, -s);
        glVertex3f(s, waterSurfaceY, -s);
        glVertex3f(s, waterSurfaceY, s);
        glVertex3f(-s, waterSurfaceY, s);
        glEnd();
        glDisable(GL_BLEND);

        glEnable(GL_LIGHTING);
    }

}