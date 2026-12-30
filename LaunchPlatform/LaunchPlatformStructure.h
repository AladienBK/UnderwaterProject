#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>

// دوال رسم جميع المنشآت الثابتة في منطقة منصة الإطلاق
namespace LPStructure {
    void drawPlatformStructure(GLUquadric* quadric, int texMetal, int texHazard, int texCrate);
    void drawLaunchTowerBase(int texMetal);
    void drawControlCabinSolid(GLUquadric* quadric, int texMetal, int texCrate);
    void drawDivingStation(GLUquadric* quadric, int texMetal, int texCrate);
    void drawSpotlightTowers(GLUquadric* quadric, int texMetal, int texCrate);
}