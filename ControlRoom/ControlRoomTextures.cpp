#include "ControlRoomTextures.h"
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include <cstdio>
#include <string>

namespace CRTextures {
    bool validBitmap(const char* path) {
        FILE* file = nullptr;
        if (fopen_s(&file, path, "rb") != 0)
            return false;
        BITMAPFILEHEADER header = {};
        BITMAPINFOHEADER info = {};
        bool complete = fread(&header, sizeof(header), 1, file) == 1 &&
            fread(&info, sizeof(info), 1, file) == 1;
        fseek(file, 0, SEEK_END);
        long bytes = ftell(file);
        fclose(file);
        if (!complete || bytes < 0 || header.bfType != 0x4D42 || header.bfOffBits < 54 ||
            info.biSize < sizeof(info) || info.biPlanes != 1 || info.biBitCount != 24 ||
            info.biCompression != BI_RGB || info.biWidth <= 0 || info.biWidth % 4 != 0 ||
            info.biHeight <= 0)
            return false;

        GLint limit = 0;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &limit);
        if (info.biWidth > limit || info.biHeight > limit)
            return false;

        long long dataBytes = 3LL * info.biWidth * info.biHeight;
        return header.bfOffBits + dataBytes <= bytes &&
            (info.biSizeImage == 0 || info.biSizeImage == dataBytes);
    }

    void loadBitmap(TextureManager* texMgr, int& id, const char* name) {
        // نخرج عند غياب المدير، أو إذا كانت الخامة محمّلة وصالحة أصلاً.
        if (!texMgr || (id > 0 && glIsTexture(GLuint(id))))
            return;
        id = -1;
        std::string path = std::string("assets/ControlRoom/") + name;
        if (!validBitmap(path.c_str())) {
            std::string source = __FILE__;
            size_t slash = source.find_last_of("/\\");
            if (slash == std::string::npos)
                return;
            path = source.substr(0, slash + 1) + path;
            if (!validBitmap(path.c_str()))
                return;
        }
        id = texMgr->loadBMP(path.c_str());
        if (id <= 0)
            return;

        glBindTexture(GL_TEXTURE_2D, GLuint(id));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        GLint w = 0, h = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &w);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &h);
        if (w <= 0 || h <= 0) {
            GLuint invalid = GLuint(id);
            glDeleteTextures(1, &invalid);
            id = -1;
            return;
        }
        // ثلاث قنوات RGB لكل بكسل. التصفير يحافظ على سلوك المصفوفة السابقة.
        GLubyte* pixels = new GLubyte[size_t(w) * h * 3]();
        glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
        if (gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, w, h, GL_RGB,
            GL_UNSIGNED_BYTE, pixels) == 0)
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        delete[] pixels;
    }

    void useTexture(int id) {
        if (id <= 0) {
            glDisable(GL_TEXTURE_2D);
            return;
        }
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, GLuint(id));
    }
}
