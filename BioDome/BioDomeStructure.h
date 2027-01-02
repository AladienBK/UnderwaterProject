#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>

namespace BDStructure {
    void drawFloorAndBase(GLuint texFloor, GLuint texMetal);
    void drawMetalFrame(GLUquadric* quadric);
    void drawAirlockFrame();
    void drawCentralTankOpaque(GLUquadric* quadric);
    void drawLabTable(GLUquadric* quadric, GLuint texScreen, float x, float z, float rotY);
    void drawLabTables(GLUquadric* quadric, GLuint texScreen);
    void drawSlidingDoorOpaque(float doorProgress);
}