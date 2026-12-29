#include "FogAndLighting.h"

namespace EnvFogAndLighting {

    void initFog() {
        GLfloat fogColor[] = { 0.0f, 0.08f, 0.16f, 1.0f };
        glFogi(GL_FOG_MODE, GL_LINEAR);
        glFogfv(GL_FOG_COLOR, fogColor);
        glFogf(GL_FOG_START, 100.0f);
        glFogf(GL_FOG_END, 480.0f);
        glHint(GL_FOG_HINT, GL_NICEST);
        glEnable(GL_FOG);
    }

    void setFogEnabled(bool enabled) {
        if (enabled) glEnable(GL_FOG);
        else         glDisable(GL_FOG);
    }

    void updateLightingByDepth(float camX, float camY, float camZ) {
        GLfloat lightAmb[] = { 0.18f, 0.24f, 0.32f, 1.0f };
        GLfloat lightDiff[] = { 0.35f, 0.42f, 0.52f, 1.0f };
        glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmb);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiff);
        glFogf(GL_FOG_END, 480.0f);
    }

}