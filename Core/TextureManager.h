#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include <stdio.h>

class TextureManager {
public:
    // خامات البيئة العامة (القائد)
    int sandTex;
    int rockTex;
    int skyTex;

    TextureManager() {
        sandTex = -1;
        rockTex = -1;
        skyTex = -1;
    }

    // دالة تحميل صور BMP (24-bit غير مضغوطة) مدمجة بدون الحاجة لـ texture.h
    int loadBMP(const char* filename) {
        FILE* file = NULL;
        fopen_s(&file, filename, "rb");
        if (!file) {
            MessageBoxA(NULL, filename, "Missing Texture", MB_OK);
            return -1;
        }
        if (!file) return -1;

        unsigned char header[54];
        if (fread(header, 1, 54, file) != 54) {
            fclose(file);
            return -1;
        }
        if (header[0] != 'B' || header[1] != 'M') {
            fclose(file);
            return -1;
        }

        unsigned int dataPos = *(int*)&(header[0x0A]);
        unsigned int imageSize = *(int*)&(header[0x22]);
        unsigned int width = *(int*)&(header[0x12]);
        unsigned int height = *(int*)&(header[0x16]);

        if (imageSize == 0) imageSize = width * height * 3;
        if (dataPos == 0)   dataPos = 54;

        unsigned char* data = new unsigned char[imageSize];
        fseek(file, dataPos, SEEK_SET);
        fread(data, 1, imageSize, file);
        fclose(file);

        // تحويل BGR إلى RGB (لأن صيغة BMP تخزن الألوان بالعكس)
        for (unsigned int i = 0; i < imageSize; i += 3) {
            unsigned char temp = data[i];
            data[i] = data[i + 2];
            data[i + 2] = temp;
        }

        GLuint textureID;
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

        delete[] data;
        return (int)textureID;
    }

    // دالة تحميل جميع الخامات داخل InitGL()
    void loadAll() {
        sandTex = loadBMP("assets/Environment/sand.bmp");
        rockTex = loadBMP("assets/Environment/rock.bmp");
        skyTex = loadBMP("assets/Environment/water_sky.bmp");

        if (sandTex != -1) {
            glBindTexture(GL_TEXTURE_2D, sandTex);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        }
    }
};