#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>

namespace SWScene {
    void drawSeabed(GLUquadric* quad, int rustTex, int metalTex, int woodTex);
    void drawDoor(GLUquadric* quad, int rustTex, int metalTex, float doorSlide);
    void drawMachines(GLUquadric* quad, int rustTex, int metalTex, float gearAngle, float time);
    void drawLife(GLUquadric* quad, float time);
    void drawLamp(GLUquadric* quad, bool lightOn, int frameCounter, float time);
    void drawGlass(GLUquadric* quad);
    void drawSunRays(float time);
}