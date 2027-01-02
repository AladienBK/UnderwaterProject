#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>

namespace SWCommon {
    extern const float ORIGIN_X, ORIGIN_Y, ORIGIN_Z;
    extern const float PI, DEG, TILT, LIFT;
    extern const float SCALE, CENTER_X, CENTER_Z;
    extern const float NOSE, CYL, BREAK, RAD, HULL_Y;
    extern const float PORTS[4];
    extern const int NPORTS;
    extern const float PORT_Y, PORT_R;

    float spreadX(float x);
    float spreadZ(float z);
    float hashf(int n);
    float radiusAt(float x);
    float dent(float x, float a);
    float chord(float y);
    void hullPoint(float x, float a, float off, float* p);
    bool isHole(float x, float a);

    // أدوات الرسم المشتركة
    void useTexture(int tex, float r, float g, float b);
    void box(float x0, float x1, float y0, float y1, float z0, float z1);
    void beam(GLUquadric* quad, float x0, float y0, float z0, float x1, float y1, float z1, float r0, float r1);
    void rope(float x0, float y0, float z0, float x1, float y1, float z1, float sag);
    void torus(float R, float r);
}