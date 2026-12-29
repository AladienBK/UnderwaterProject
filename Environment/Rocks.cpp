#include "Rocks.h"

namespace EnvRocks {

    // مواقع الصخور موحدة في مكان واحد لضمان تطابق الرسم والتصادم
    static const float rockPos[8][3] = {
        { -250.0f, 0.0f, -250.0f },{ -250.0f, 0.0f,  250.0f },
        { 0.0f, 0.0f, -250.0f },{ 0.0f, 0.0f,  260.0f },
        { -260.0f, 0.0f,    0.0f },{ 190.0f, 0.0f, -240.0f },
        { 190.0f, 0.0f,  240.0f },{ -130.0f, 0.0f,  260.0f }
    };

    void registerColliders(Camera& cam) {
        float r = 16.0f;
        for (int i = 0; i < 8; i++) {
            cam.addCollider(rockPos[i][0] - r, rockPos[i][0] + r,
                -5.0f, 35.0f,
                rockPos[i][2] - r, rockPos[i][2] + r, true);
        }
    }

    void draw(TextureManager* texMgr) {
        if (texMgr != NULL && texMgr->rockTex != -1) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, texMgr->rockTex);
            glColor3f(1.0f, 1.0f, 1.0f);
        }
        else {
            glColor3f(0.18f, 0.23f, 0.27f);
        }

        GLUquadric* quad = gluNewQuadric();
        gluQuadricTexture(quad, GL_TRUE);

        for (int i = 0; i < 8; i++) {
            glPushMatrix();
            glTranslatef(rockPos[i][0], rockPos[i][1], rockPos[i][2]);
            glScalef(16.0f, 12.0f + (i % 3) * 3.0f, 16.0f);
            gluSphere(quad, 1.0, 14, 12);
            glPopMatrix();
        }

        gluDeleteQuadric(quad);
        glDisable(GL_TEXTURE_2D);
    }

}