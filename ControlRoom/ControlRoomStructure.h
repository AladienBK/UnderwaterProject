#pragma once

namespace CRStructure {
    // رسم الغرفة الرئيسية الثمانية وجدرانها ونوافذها
    void drawRoom(int deckTex, int hullTex, float innerDoorZ);
    // رسم حجرة الضغط (Airlock) ومدخلها الدائري
    void drawAirlock(int deckTex, int hullTex, float outerDoorZ);
}