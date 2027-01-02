#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>

namespace SWHull {
    void drawHull(GLUquadric* quad, int rustTex, int metalTex);
    void drawTower(GLUquadric* quad, int rustTex, int metalTex);
    void drawStern(GLUquadric* quad, int rustTex);
    void drawInterior(GLUquadric* quad, int rustTex, int metalTex, int deckTex, int woodTex);
}