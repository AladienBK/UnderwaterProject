#include "LaunchPlatformCommon.h"

namespace LPCommon {

    // تفعيل الخامة إذا كانت محمّلة بنجاح، وإلا تعطيل الإكساء لمنع الأخطاء
    void bindTex(int texID) {
        if (texID != -1) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, (GLuint)texID);
        }
        else {
            glDisable(GL_TEXTURE_2D);
        }
    }

    // تفعيل التوهج الذاتي للمصابيح والشاشات واللهب
    void setEmissive(float r, float g, float b) {
        GLfloat em[] = { r, g, b, 1.0f };
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, em);
    }

    // إعادة التوهج إلى الصفر حتى لا تتوهج المجسمات التالية بالخطأ
    void resetEmissive() {
        GLfloat noEm[] = { 0.0f, 0.0f, 0.0f, 1.0f };
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, noEm);
    }

    // رسم متوازي مستطيلات متمركز حول (0,0,0) مع النواظم وإحداثيات الإكساء
    void drawBox(float w, float h, float d, float repX, float repY) {
        float hx = w * 0.5f;
        float hy = h * 0.5f;
        float hz = d * 0.5f;

        glBegin(GL_QUADS);
        // الأمامي (+Z)
        glNormal3f(0.0f, 0.0f, 1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy, hz);
        glTexCoord2f(repX, 0.0f); glVertex3f(hx, -hy, hz);
        glTexCoord2f(repX, repY); glVertex3f(hx, hy, hz);
        glTexCoord2f(0.0f, repY); glVertex3f(-hx, hy, hz);

        // الخلفي (-Z)
        glNormal3f(0.0f, 0.0f, -1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(hx, -hy, -hz);
        glTexCoord2f(repX, 0.0f); glVertex3f(-hx, -hy, -hz);
        glTexCoord2f(repX, repY); glVertex3f(-hx, hy, -hz);
        glTexCoord2f(0.0f, repY); glVertex3f(hx, hy, -hz);

        // الأيسر (-X)
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy, -hz);
        glTexCoord2f(repX, 0.0f); glVertex3f(-hx, -hy, hz);
        glTexCoord2f(repX, repY); glVertex3f(-hx, hy, hz);
        glTexCoord2f(0.0f, repY); glVertex3f(-hx, hy, -hz);

        // الأيمن (+X)
        glNormal3f(1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(hx, -hy, hz);
        glTexCoord2f(repX, 0.0f); glVertex3f(hx, -hy, -hz);
        glTexCoord2f(repX, repY); glVertex3f(hx, hy, -hz);
        glTexCoord2f(0.0f, repY); glVertex3f(hx, hy, hz);

        // العلوي (+Y)
        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, hy, hz);
        glTexCoord2f(repX, 0.0f); glVertex3f(hx, hy, hz);
        glTexCoord2f(repX, repY); glVertex3f(hx, hy, -hz);
        glTexCoord2f(0.0f, repY); glVertex3f(-hx, hy, -hz);

        // السفلي (-Y)
        glNormal3f(0.0f, -1.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy, -hz);
        glTexCoord2f(repX, 0.0f); glVertex3f(hx, -hy, -hz);
        glTexCoord2f(repX, repY); glVertex3f(hx, -hy, hz);
        glTexCoord2f(0.0f, repY); glVertex3f(-hx, -hy, hz);
        glEnd();
    }

    // رسم أسطوانة عمودية على محور +Y مع أغطيتها السفلية والعلوية
    void drawCylinderY(GLUquadric* quadric, float baseR, float topR, float height, int slices) {
        glPushMatrix();
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(quadric, baseR, topR, height, slices, 4);

        if (baseR > 0.0f) {
            glPushMatrix();
            glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
            gluDisk(quadric, 0.0f, baseR, slices, 1);
            glPopMatrix();
        }
        if (topR > 0.0f) {
            glPushMatrix();
            glTranslatef(0.0f, 0.0f, height);
            gluDisk(quadric, 0.0f, topR, slices, 1);
            glPopMatrix();
        }
        glPopMatrix();
    }

}