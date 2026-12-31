
#include "Shipwreck.h"
#include <math.h>

extern Camera camera;   // „⁄—›… ›Ì main.cpp

#ifndef GL_REPEAT
#define GL_REPEAT 0x2901
#endif

static const float ORIGIN_X = 132.0f, ORIGIN_Y = -28.0f, ORIGIN_Z = 120.0f;
static const float PI = 3.14159265f, DEG = 3.14159265f / 180.0f;
static const float TILT = 3.0f, LIFT = 0.7f;

//  ﬂ»Ì— «·€Ê«’… »‰›” «·‰”»… »ﬂ· «·„Õ«Ê—: ÿÊ·Â« Ì’Ì— 160
static const float SCALE = 160.0f / 104.9f;
static const float CENTER_X = 6.46f, CENTER_Z = 0.0f;    // „—ﬂ“ «·€Ê«’… ﬁ»· «· ﬂ»Ì—

//  Ê“Ì⁄ «·’ŒÊ— Ê«·Õÿ«„ ·Ì„·√ „—»⁄ 160◊160 („Ê«ﬁ⁄ ›ﬁÿ »œÊ‰  €ÌÌ— √‘ﬂ«·Â«)
static float spreadX(float x) { return CENTER_X + (x + 3.33f) * 0.78f; }
static float spreadZ(float z) { return z * 1.2f; }

// √»⁄«œ «·€Ê«’…: √”ÿÊ«‰… „ÕÊ—Â« X ° ‰’› ﬁÿ—Â« RAD Ê„—ﬂ“Â« »«— ›«⁄ HULL_Y
static const float NOSE = -46.0f, CYL = -30.0f, BREAK = 28.0f;
static const float RAD = 11.0f, HULL_Y = 8.0f;

static const float PORTS[] = { -25, -19, 14, 20 };    // ‰Ê«›– œ«∆—Ì… ⁄·Ï «·Ã«‰»Ì‰
static const int   NPORTS = 4;
static const float PORT_Y = 6.5f, PORT_R = 1.3f;

static float hashf(int n)
{
    float v = sinf(n * 12.9898f) * 43758.5453f;
    return v - floorf(v);
}

// ‰’› «·ﬁÿ—: „ﬁœ„… „” œÌ—… À„ √”ÿÊ«‰…
static float radiusAt(float x)
{
    if (x >= CYL) return RAD;
    float k = (CYL - x) / (CYL - NOSE);
    if (k > 1) k = 1;
    return RAD * sqrtf(1.0f - k * k * 0.97f);
}

// «‰»⁄«Ã«  „‰ «·÷€ÿ Ê«·«— ÿ«„: „ﬁœ«— œŒÊ· «·’›«∆Õ ··œ«Œ·
static float dent(float x, float a)
{
    float d[4][4] = { {-31, 40, 6, 2.2f}, {-14, 120, 7, 2.6f}, {18, 60, 6, 1.8f}, {8, 165, 8, 2.0f} };
    float sum = 0;                                // x , «·“«ÊÌ… , ‰’› «·ﬁÿ— , «·⁄„ﬁ
    for (int i = 0; i < 4; i++) {
        float dx = x - d[i][0], da = (a - d[i][1]) * DEG * RAD;
        float q = (dx * dx + da * da) / (d[i][2] * d[i][2]);
        if (q < 1) sum += d[i][3] * (1 - q) * (1 - q);
    }
    return sum;
}

Shipwreck::Shipwreck()
{
    quad = NULL;
    rustTex = metalTex = deckTex = woodTex = -1;
    staticList = 0;
    doorOpen = false;
    lightOn = true;
    prevJ = prevK = registered = false;
    doorSlide = gearAngle = time = 0.0f;
    frameCounter = 0;
    doorCollider = -1;
}

void Shipwreck::init()
{
    quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
    gluQuadricTexture(quad, GL_TRUE);

    int* ids[] = { &rustTex, &metalTex, &deckTex, &woodTex };
    const char* files[] = { "assets/ship_rust.bmp", "assets/ship_metal.bmp",
                            "assets/ship_deck.bmp", "assets/ship_wood.bmp" };
    for (int i = 0; i < 4; i++) {
        *ids[i] = textures.loadBMP(files[i]);
        if (*ids[i] != -1) {
            glBindTexture(GL_TEXTURE_2D, *ids[i]);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

            // Mipmaps: ‰”Œ „’€—… „‰ «·’Ê—…  „‰⁄  ‘ÊÌ‘ «·Œ«„… „‰ »⁄Ìœ
            GLint w = 0, h = 0;
            glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &w);
            glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &h);
            unsigned char* pixels = new unsigned char[w * h * 4];
            glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
            gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            delete[] pixels;
        }
    }

    staticList = glGenLists(1);          // «·√Ã“«¡ «·À«» …  ı—”„ „—… Ê ıŒ“¯‰
    glNewList(staticList, GL_COMPILE);
    drawHull();
    drawTower();
    drawStern();
    drawInterior();
    drawSeabed();
    glEndList();

    registerColliders(camera);
}

void Shipwreck::update()
{
    time += 0.016f;
    // «· —Ê” Ê«·„—«ÊÕ Ê«·„ﬂ«»” „ Êﬁ›… ·√‰ «·€Ê«’… „Õÿ„… (gearAngle Ì»ﬁÏ ’›—«)
    frameCounter = (frameCounter + 1) % 60;

    if (doorOpen && doorSlide < 12.0f) doorSlide += 0.12f;
    if (!doorOpen && doorSlide > 0.0f) doorSlide -= 0.12f;

    // «· Õﬂ„ » ’«œ„ «·»«» «·Ã«‰»Ì ›ﬁÿ∫  ’«œ„ «·”ﬁ› Ì»ﬁÏ À«» « œ«∆„«
    if (doorCollider != -1) {
        float lx = (camera.getX() - ORIGIN_X) / SCALE + CENTER_X;
        float lz = (camera.getZ() - ORIGIN_Z) / SCALE + CENTER_Z;
        bool inDoorway = lx > -7.5f && lx < 7.5f && lz > 7.8f && lz < 13.8f;
        if (doorSlide > 9.0f)  camera.setColliderActive(doorCollider, false);
        else if (!inDoorway)   camera.setColliderActive(doorCollider, true);
    }
}

void Shipwreck::handleKey(bool keys[256])
{
    if (keys['J'] && !prevJ) doorOpen = !doorOpen;
    if (keys['K'] && !prevK) lightOn = !lightOn;
    prevJ = keys['J'];
    prevK = keys['K'];
}

// ===================== √œÊ«  «·—”„ =====================
void Shipwreck::useTexture(int tex, float r, float g, float b)
{
    if (tex != -1) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, tex);
    }
    else {
        glDisable(GL_TEXTURE_2D);
    }
    glColor3f(r, g, b);
}

// ’‰œÊﬁ: ﬂ· ÊÃÂ „ﬁ”„ ·„—»⁄«  ’€Ì—… Õ Ï  ŸÂ— «·≈÷«¡… «·‰ﬁÿÌ…
void Shipwreck::box(float x0, float x1, float y0, float y1, float z0, float z1)
{
    float w = x1 - x0, h = y1 - y0, d = z1 - z0;
    float f[6][12] = {   // ‰ﬁÿ… «·»œ«Ì… ° ÷·⁄ u ° ÷·⁄ v ° «·‰«Ÿ„
        { x0,y0,z1,  w,0,0,  0,h,0,  0,0,1 },  { x1,y0,z0, -w,0,0,  0,h,0,  0,0,-1 },
        { x1,y0,z1,  0,0,-d, 0,h,0,  1,0,0 },  { x0,y0,z0,  0,0,d,  0,h,0, -1,0,0 },
        { x0,y1,z1,  w,0,0,  0,0,-d, 0,1,0 },  { x0,y0,z0,  w,0,0,  0,0,d,  0,-1,0 } };
    for (int k = 0; k < 6; k++) {
        float* p = f[k];
        int nu = (int)((fabsf(p[3]) + fabsf(p[4]) + fabsf(p[5])) / 3) + 1;
        int nv = (int)((fabsf(p[6]) + fabsf(p[7]) + fabsf(p[8])) / 3) + 1;
        glNormal3f(p[9], p[10], p[11]);
        glBegin(GL_QUADS);
        for (int i = 0; i < nu; i++)
            for (int j = 0; j < nv; j++)
                for (int c = 0; c < 4; c++) {
                    float a = (float)(i + (c == 1 || c == 2)) / nu;
                    float b = (float)(j + (c >= 2)) / nv;
                    float x = p[0] + a * p[3] + b * p[6];
                    float y = p[1] + a * p[4] + b * p[7];
                    float z = p[2] + a * p[5] + b * p[8];
                    glTexCoord2f((x + z) / 12, (y + z) / 12);
                    glVertex3f(x, y, z);
                }
        glEnd();
    }
}

// ⁄«—÷… √”ÿÊ«‰Ì… »Ì‰ ‰ﬁÿ Ì‰ (’Ê«—Ì ° Ã”Ê— ° √÷·«⁄)
void Shipwreck::beam(float x0, float y0, float z0, float x1, float y1, float z1, float r0, float r1)
{
    float dx = x1 - x0, dy = y1 - y0, dz = z1 - z0;
    float len = sqrtf(dx * dx + dy * dy + dz * dz);
    if (len < 0.001f) return;
    glPushMatrix();
    glTranslatef(x0, y0, z0);
    float angle = acosf(dz / len) * 180 / PI;
    if (fabsf(dx) + fabsf(dy) < 0.001f) glRotatef(dz < 0 ? 180.0f : 0.0f, 1, 0, 0);
    else glRotatef(angle, -dy, dx, 0);
    gluCylinder(quad, r0, r1, len, 10, (int)(len / 4) + 1);
    gluDisk(quad, 0, r0, 10, 1);
    glTranslatef(0, 0, len);
    gluDisk(quad, 0, r1, 10, 1);
    glPopMatrix();
}

// Õ»· „— ŒÚ: Œÿ „‰ﬂ”— Ì‰Õ‰Ì ··√”›·
void Shipwreck::rope(float x0, float y0, float z0, float x1, float y1, float z1, float sag)
{
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 12; i++) {
        float t = i / 12.0f;
        glVertex3f(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t - sag * sinf(t * PI), z0 + (z1 - z0) * t);
    }
    glEnd();
}

// Õ·ﬁ… (‰Ê«›– ° œÊ·«» «·ﬁÌ«œ… ° ”·”·… «·„—”«…)
void Shipwreck::torus(float R, float r)
{
    for (int i = 0; i < 24; i++) {
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= 8; j++) {
            float b = j * 2 * PI / 8;
            for (int k = 0; k <= 1; k++) {
                float a = (i + k) * 2 * PI / 24;
                glNormal3f(cosf(b) * cosf(a), cosf(b) * sinf(a), sinf(b));
                glVertex3f((R + r * cosf(b)) * cosf(a), (R + r * cosf(b)) * sinf(a), r * sinf(b));
            }
        }
        glEnd();
    }
}

// ===================== ÂÌﬂ· «·€Ê«’… =====================
// ‰ﬁÿ… ⁄·Ï «·ÂÌﬂ·: x ⁄·Ï «·ÿÊ· ° a “«ÊÌ… «·„ﬁÿ⁄ »«·œ—Ã«  (0 »« Ã«Â +Z ° 90 ··√⁄·Ï)
void Shipwreck::hullPoint(float x, float a, float off, float* p)
{
    float r = radiusAt(x) - dent(x, a) + off;
    p[0] = x;
    p[1] = HULL_Y + r * sinf(a * DEG);
    p[2] = r * cosf(a * DEG);
}

// «·› Õ« : «·»«» ° «·‰Ê«›– ° ’›«∆Õ „›ﬁÊœ…
bool Shipwreck::isHole(float x, float a)
{
    float r = radiusAt(x), y = HULL_Y + r * sinf(a * DEG);
    float z = r * cosf(a * DEG);
    // › Õ… «·»«» «·Ã«‰»Ì «·√’·Ì… ··œŒÊ· Ê«·Œ—ÊÃ „‰ Ã«‰» «·€Ê«’…
    if (z > 0 && x > -6 && x < 6 && y < 9.5f) return true;

    // › Õ… œ«∆—Ì… √⁄·Ï «·€Ê«’…:  »ﬁÏ Ÿ«Â—…  Õ  «·€ÿ«¡ «·⁄·ÊÌ «·À«» 
    float dx = x;
    float dz = (a - 90.0f) * DEG * RAD;
    if (dx * dx + dz * dz < 3.2f * 3.2f) return true;
    for (int i = 0; i < NPORTS; i++) {
        float dx = x - PORTS[i], dy = y - PORT_Y;
        if (dx * dx + dy * dy < PORT_R * PORT_R) return true;
    }
    // ›ÃÊ«  ﬂ»Ì—… ›Ì «·‰’› «·⁄·ÊÌ: x , «·“«ÊÌ… , ‰’› ÿÊ· , ‰’› ⁄—÷ »«·“«ÊÌ…
    float h[7][4] = { {-3,62,8,28}, {16,115,6,22}, {-22,75,4,20}, {22,45,5,16},
                      {4,135,7,20}, {-36,70,3,22}, {10,40,2.5f,12} };
    for (int i = 0; i < 7; i++) {
        float dx = (x - h[i][0]) / h[i][2], da = (a - h[i][1]) / h[i][3];
        float jag = hashf((int)(x * 2) * 7 + (int)(a / 5) * 31 + i);  // ÕÊ«› „„“ﬁ…
        if (dx * dx + da * da < 1.25f - 0.6f * jag) return true;
    }
    // «·Õ«›… «·„ﬂ”Ê—… ⁄‰œ «·„ƒŒ—…
    if (x > BREAK - 4 * hashf((int)((a + 180) / 9) + 3)) return true;
    return false;
}

void Shipwreck::drawHull()
{
    const float dx = 0.75f, da = 5.0f;
    for (float x = NOSE; x < BREAK - 0.01f; x += dx)
        for (float a = -90; a < 270; a += da) {
            float a2 = a > 90 ? a - 360 : a;
            if (isHole(x + dx / 2, a + da / 2)) continue;
            if (x > -7 && x < 7 && a > -55 && a < 15) continue; // ‰ —ﬂ › Õ… «·»«» «·Ã«‰»Ì

            // ·Ê‰ ﬂ· ’›ÌÕ… „Œ ·› ° Ê«·√”›· „€ÿÏ »«·ÿÕ«·»
            int plate = (int)((x + 50) / 6) * 17 + (int)((a + 90) / 30);
            float tone = 0.75f + 0.35f * hashf(plate);
            float low = (a < -10 || a > 190) ? 0.35f : 0.0f;
            bool seam = fmodf(x + 50, 6.0f) < dx;                // Œÿ «··Õ«„
            if (seam) tone *= 0.6f;

            float xs[4] = { x, x + dx, x + dx, x };
            float as[4] = { a, a, a + da, a + da };
            for (int layer = 0; layer < 2; layer++) {          // Œ«—ÃÌ À„ œ«Œ·Ì
                if (layer == 0) {
                    useTexture(rustTex, tone * (1 - low), tone * (1 - low * 0.2f), tone * (1 - low * 0.6f));
                }
                else {
                    useTexture(metalTex, tone * 0.8f, tone * 0.85f, tone * 0.75f);
                }
                glBegin(GL_QUADS);
                for (int c = 0; c < 4; c++) {
                    float p[3];
                    hullPoint(xs[c], as[c], layer == 0 ? 0.0f : -0.45f, p);
                    float s = layer == 0 ? 1.0f : -1.0f;
                    glNormal3f(0, s * sinf(as[c] * DEG), s * cosf(as[c] * DEG));
                    glTexCoord2f(xs[c] / 18, as[c] / 70);
                    glVertex3fv(p);
                }
                glEnd();
            }
            (void)a2;
        }

    // «·√÷·«⁄ «·Õ·ﬁÌ…:  ŸÂ— „‰ «·›ÃÊ« 
    useTexture(rustTex, 0.55f, 0.4f, 0.3f);
    for (float x = -33; x <= BREAK; x += 4.6f)
        for (float a = -60; a < 240; a += 15) {
            if (x > BREAK - 6 && hashf((int)a + 500) > 0.5f) continue;
            float p[3], q[3];
            hullPoint(x, a, -0.7f, p);
            hullPoint(x, a + 15, -0.7f, q);
            beam(p[0], p[1], p[2], q[0], q[1], q[2], 0.32f, 0.32f);
        }

    // ⁄Ê«—÷ ÿÊ·Ì… „„“ﬁ…  »—“ „‰ „ﬂ«‰ «·ﬂ”—
    for (int i = 0; i < 14; i++) {
        float a = -20 + i * 17.0f, p[3];
        hullPoint(BREAK - 5, a, -0.6f, p);
        float L = 4 + 6 * hashf(i + 40);
        beam(p[0], p[1], p[2], p[0] + L, p[1] + 3 * hashf(i + 41) - 2, p[2] + 3 * hashf(i + 42) - 1.5f,
            0.3f, 0.1f);
    }

    // ’›«∆Õ „ﬁ‘—… Ê„‰Õ‰Ì… ··Œ«—Ã ÕÊ· «·›ÃÊ« 
    float peel[9][2] = { {-9,72}, {3,44}, {-1,92}, {13,128}, {21,100}, {-23,96}, {26,58}, {10,140}, {-37,50} };
    for (int i = 0; i < 9; i++) {
        float p[3];
        hullPoint(peel[i][0], peel[i][1], 0, p);
        useTexture(rustTex, 0.8f, 0.6f, 0.45f);
        glPushMatrix();
        glTranslatef(p[0], p[1], p[2]);
        glRotatef(-peel[i][1], 1, 0, 0);
        glRotatef(25 + 40 * hashf(i), 0, 0, 1);
        box(0, 2 + 2 * hashf(i + 1), -0.1f, 0.1f, -1.2f, 1.2f);
        glPopMatrix();
    }

    // ’›Ê› «·»—«€Ì
    useTexture(rustTex, 0.45f, 0.35f, 0.28f);
    for (float x = CYL; x < BREAK - 4; x += 6)
        for (float a = -30; a < 210; a += 9) {
            float p[3];
            if (isHole(x + 0.4f, a)) continue;
            hullPoint(x + 0.4f, a, 0.05f, p);
            glPushMatrix();
            glTranslatef(p[0], p[1], p[2]);
            gluSphere(quad, 0.17f, 5, 4);
            glPopMatrix();
        }

    // √ÿ— «·‰Ê«›–
    useTexture(metalTex, 0.75f, 0.6f, 0.3f);
    for (int i = 0; i < NPORTS; i++)
        for (int side = -1; side <= 1; side += 2) {
            float z = side * sqrtf(RAD * RAD - (PORT_Y - HULL_Y) * (PORT_Y - HULL_Y));
            glPushMatrix();
            glTranslatef(PORTS[i], PORT_Y, z);
            torus(PORT_R + 0.2f, 0.4f);
            glPopMatrix();
        }

    // √‰«»Ì» «·ÿÊ—»Ìœ ›Ì «·„ﬁœ„…
    useTexture(metalTex, 0.35f, 0.3f, 0.25f);
    for (int i = -1; i <= 1; i += 2) {
        glPushMatrix();
        glTranslatef(NOSE + 1.3f, 6, i * 2.6f);
        glRotatef(90, 0, 1, 0);
        torus(1.3f, 0.35f);
        glPopMatrix();
    }
    // Ã‰ÌÕ √„«„Ì ”·Ì„ Ê¬Œ— „ﬂ”Ê— ”«ﬁÿ
    useTexture(rustTex, 0.7f, 0.55f, 0.4f);
    box(-35, -30, 6.6f, 7.2f, 8, 17);
    glPushMatrix();
    glTranslatef(-30, 0.8f, -20);
    glRotatef(35, 0, 1, 0);
    glRotatef(8, 1, 0, 0);
    box(-2.5f, 2.5f, -0.3f, 0.3f, -4.5f, 4.5f);
    glPopMatrix();
}

// ===================== »—Ã «·ﬁÌ«œ… «·„«∆· =====================
void Shipwreck::drawTower()
{
    glPushMatrix();
    glTranslatef(-13, HULL_Y + RAD - 1, 0);
    glRotatef(-13, 1, 0, 0);                 // „«∆· „‰ «·’œ„…
    glRotatef(4, 0, 0, 1);

    // Ãœ«— »Ì÷«ÊÌ „‰ ’›«∆Õ ° »⁄÷Â« „›ﬁÊœ
    for (int i = 0; i < 32; i++)
        for (int j = 0; j < 8; j++) {
            if ((j > 5 && hashf(i * 9 + j) > 0.45f) || hashf(i / 2 * 13 + j / 2) > 0.85f) continue;
            float a = i * 2 * PI / 32, b = (i + 1) * 2 * PI / 32;
            float y0 = j * 1.2f, y1 = y0 + 1.2f;
            float t = 0.7f + 0.4f * hashf(i / 3 * 5 + j / 2);
            useTexture(rustTex, t, t * 0.95f, t * 0.9f);
            glBegin(GL_QUADS);
            glNormal3f(cosf(a), 0, sinf(a));
            glTexCoord2f(i / 8.0f, j / 6.0f);        glVertex3f(8 * cosf(a), y0, 3.8f * sinf(a));
            glTexCoord2f((i + 1) / 8.0f, j / 6.0f);  glVertex3f(8 * cosf(b), y0, 3.8f * sinf(b));
            glTexCoord2f((i + 1) / 8.0f, (j + 1) / 6.0f); glVertex3f(8 * cosf(b), y1, 3.8f * sinf(b));
            glTexCoord2f(i / 8.0f, (j + 1) / 6.0f);  glVertex3f(8 * cosf(a), y1, 3.8f * sinf(a));
            glEnd();
        }
    // „‰«ŸÌ— „‰Õ‰Ì… Ê„œŒ‰… «·⁄«œ„
    useTexture(metalTex, 0.55f, 0.5f, 0.45f);
    beam(-2, 4, 0, -2, 17, 0, 0.45f, 0.35f);
    beam(-2, 17, 0, -4.5f, 17.5f, 0.5f, 0.35f, 0.3f);
    beam(1, 4, 0, 2.5f, 14, 1, 0.3f, 0.25f);
    useTexture(rustTex, 0.6f, 0.4f, 0.3f);
    beam(4.5f, 3, 0, 5.5f, 13, -0.5f, 1.3f, 1.1f);           // «·„œŒ‰…
    glPushMatrix();
    glTranslatef(5.5f, 13, -0.5f);
    glRotatef(90, 1, 0, 0);
    torus(1.15f, 0.25f);
    glPopMatrix();
    glPopMatrix();

    // œ—«»“Ì‰ «·”ÿÕ «·„ ﬂ”—
    useTexture(rustTex, 0.55f, 0.45f, 0.35f);
    for (int i = 0; i < 16; i++) {
        float x = -30.0f + i * 3.5f, y = HULL_Y + RAD - 0.3f;
        if (x > -22 && x < -4) continue;
        if (hashf(i + 90) > 0.75f) continue;
        float lean = hashf(i + 91) - 0.5f;
        beam(x, y - dent(x, 90), 2, x + lean, y + 2.4f, 2 + lean, 0.15f, 0.12f);
        if (hashf(i + 92) > 0.4f) beam(x + lean, y + 2.4f, 2 + lean, x + 3.5f, y + 2.0f + lean, 2, 0.12f, 0.12f);
    }

    // √”·«ﬂ Êﬂ«»·«  „ œ·Ì…
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glColor3f(0.06f, 0.06f, 0.05f);
    glLineWidth(2.0f);
    rope(-16, 34, -3, -44, 14, 0, 3);
    rope(-12, 30, -2, 25, 19, 1, 5);
    for (int i = 0; i < 14; i++) {
        float x = -10 + 36 * hashf(i + 20), z = 8 * hashf(i + 21) - 4;
        rope(x, 18, z, x + 2 * hashf(i + 22), 10 + 5 * hashf(i + 23), z + 1, 0);
    }
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);
}

// ===================== «·„ƒŒ—… «·„‰›’·… =====================
void Shipwreck::drawStern()
{
    glPushMatrix();
    glTranslatef(37, -1.5f, -4);
    glRotatef(16, 0, 1, 0);                 // «‰›’·  Ê«” œ«— 
    glRotatef(22, 1, 0, 0);                 // Ê„«·  ⁄·Ï Ã‰»Â«
    glRotatef(-5, 0, 0, 1);

    for (int i = 0; i < 24; i++)
        for (int j = 0; j < 36; j++) {
            float x0 = i * 0.75f, x1 = x0 + 0.75f;
            if (x0 < 5 * hashf(j / 2 + 70)) continue;             // Õ«›… „„“ﬁ…
            if (hashf(i / 3 * 11 + j / 3) > 0.88f) continue;      // ’›«∆Õ „›ﬁÊœ…
            float t = 0.65f + 0.45f * hashf(i / 6 * 7 + j / 4);
            useTexture(rustTex, t, t * 0.93f, t * 0.85f);
            glBegin(GL_QUADS);
            for (int c = 0; c < 4; c++) {
                float x = (c == 1 || c == 2) ? x1 : x0;
                float a = (j + (c >= 2)) * 2 * PI / 36;
                float r = RAD - (RAD - 2) * powf(x / 18, 1.6f);
                glNormal3f(0.3f, sinf(a), cosf(a));
                glTexCoord2f(x / 18, a);
                glVertex3f(x, HULL_Y + r * sinf(a), r * cosf(a));
            }
            glEnd();
        }
    useTexture(rustTex, 0.5f, 0.36f, 0.28f);
    for (float x = 3; x < 14; x += 4) {
        float r = RAD - (RAD - 2) * powf(x / 18, 1.6f) - 0.4f;
        glPushMatrix();
        glTranslatef(x, HULL_Y, 0);
        glRotatef(90, 0, 1, 0);
        torus(r, 0.35f);
        glPopMatrix();
    }
    // “⁄«‰› «·œ›…
    useTexture(rustTex, 0.7f, 0.5f, 0.36f);
    box(12, 17, HULL_Y - 0.3f, HULL_Y + 0.3f, -11, 11);
    box(12, 17, HULL_Y - 8, HULL_Y + 11, -0.3f, 0.3f);
    glPopMatrix();
}

// ===================== „‰ «·œ«Œ· =====================
// Õ«Ã“ œ«∆—Ì ›ÌÂ › Õ… „—Ê—
static float chord(float y)
{
    float r = RAD - 0.5f, d = r * r - (y - HULL_Y) * (y - HULL_Y);
    return d > 0 ? sqrtf(d) : 0;
}

void Shipwreck::drawInterior()
{
    // √—÷Ì… „‰ ‘»ﬂ „⁄œ‰Ì
    useTexture(deckTex, 0.75f, 0.75f, 0.72f);
    float fw = chord(0.2f);
    for (float x = -32; x < BREAK - 1; x += 2)
        for (float z = -fw; z < fw - 0.1f; z += fw / 4) {
            glNormal3f(0, 1, 0);
            glBegin(GL_QUADS);
            glTexCoord2f(x / 8, z / 8);                 glVertex3f(x, 0.2f, z);
            glTexCoord2f((x + 2) / 8, z / 8);           glVertex3f(x + 2, 0.2f, z);
            glTexCoord2f((x + 2) / 8, (z + fw / 4) / 8); glVertex3f(x + 2, 0.2f, z + fw / 4);
            glTexCoord2f(x / 8, (z + fw / 4) / 8);      glVertex3f(x, 0.2f, z + fw / 4);
            glEnd();
        }

    // «·ÕÊ«Ã“: «·ÿÊ—»Ìœ | «· Õﬂ„ | «·„Õ—ﬂ«  | Ãœ«— «·ﬂ”—
    float walls[] = { -16, 10, BREAK - 5 };
    for (int k = 0; k < 3; k++) {
        float x = walls[k];
        useTexture(metalTex, 0.6f, 0.65f, 0.55f);
        glNormal3f(-1, 0, 0);
        for (float y = 0.2f; y < HULL_Y + RAD - 1; y += 0.9f) {
            float y2 = y + 0.9f, w1 = chord(y), w2 = chord(y2);
            float in = (k < 2 && y < 10) ? 4.5f : 0;
            for (int s = -1; s <= 1; s += 2) {
                glBegin(GL_QUADS);
                glTexCoord2f(in / 8, y / 8);  glVertex3f(x, y, s * in);
                glTexCoord2f(w1 / 8, y / 8);  glVertex3f(x, y, s * w1);
                glTexCoord2f(w2 / 8, y2 / 8); glVertex3f(x, y2, s * w2);
                glTexCoord2f(in / 8, y2 / 8); glVertex3f(x, y2, s * in);
                glEnd();
            }
        }
        if (k < 2) {                                        // ≈ÿ«— «·› Õ…
            useTexture(rustTex, 0.7f, 0.5f, 0.35f);
            box(x - 0.4f, x + 0.4f, 0, 10.6f, 4.5f, 5.3f);
            box(x - 0.4f, x + 0.4f, 0, 10.6f, -5.3f, -4.5f);
            box(x - 0.4f, x + 0.4f, 10, 10.8f, -5.3f, 5.3f);
        }
    }

    // €—›… «·ÿÊ—»Ìœ: ÿÊ—»Ìœ«  ⁄·Ï ÕÊ«„· Ê’‰«œÌﬁ
    for (int i = 0; i < 2; i++) {
        float y = 2.0f + i * 3.0f;
        useTexture(metalTex, 0.55f, 0.6f, 0.5f);
        beam(-31, y, -7, -20, y, -7, 1.1f, 1.1f);
        glPushMatrix();
        glTranslatef(-31, y, -7);
        gluSphere(quad, 1.1f, 12, 10);
        glPopMatrix();
        useTexture(rustTex, 0.5f, 0.35f, 0.25f);
        box(-29, -28.4f, 0, y - 1, -8, -6);
        box(-23, -22.4f, 0, y - 1, -8, -6);
    }
    useTexture(woodTex, 0.8f, 0.65f, 0.45f);
    box(-27, -23, 0, 3.5f, 5, 8.5f);
    box(-26, -23.5f, 3.5f, 6, 5.5f, 8);

    // €—›… «· Õﬂ„: ·ÊÕ… √ÃÂ“… Ê⁄œ«œ«  Ê„‰Ÿ«—
    useTexture(metalTex, 0.35f, 0.45f, 0.42f);
    box(-9, 7, 0, 5, -9.3f, -7);
    glDisable(GL_TEXTURE_2D);
    for (int i = 0; i < 6; i++) {
        float x = -7.6f + i * 2.6f;
        glColor3f(0.75f, 0.72f, 0.55f);
        glPushMatrix();
        glTranslatef(x, 3.6f, -6.95f);
        gluDisk(quad, 0, 0.8f, 18, 1);
        glColor3f(0.2f, 0.05f, 0.02f);
        beam(0, 0, 0.05f, 0.6f * cosf(i * 1.3f), 0.6f * sinf(i * 1.3f), 0.05f, 0.08f, 0.03f);
        glPopMatrix();
        glColor3f(i % 2 ? 0.1f : 0.5f, i % 2 ? 0.4f : 0.05f, 0.05f);
        box(x - 0.3f, x + 0.3f, 1.6f, 2.2f, -7, -6.8f);
    }
    useTexture(metalTex, 0.3f, 0.45f, 0.4f);                 // ‘«‘…
    box(-4, 2, 5.2f, 8, -8.2f, -8);
    useTexture(metalTex, 0.6f, 0.55f, 0.4f);                 // ⁄„Êœ «·„‰Ÿ«—
    beam(-7, 0, 0 - 2.5f, -7, 18, -2.5f, 0.55f, 0.55f);
    beam(-8.6f, 5.2f, -2.5f, -5.4f, 5.2f, -2.5f, 0.2f, 0.2f);

    // €—›… «·„Õ—ﬂ« : „Õ—ﬂ œÌ“· Ê√‰«»Ì»
    useTexture(metalTex, 0.45f, 0.5f, 0.45f);
    box(13, 21, 0, 3.2f, -8.5f, -4.5f);
    for (int i = 0; i < 4; i++) {
        useTexture(rustTex, 0.75f, 0.55f, 0.4f);
        beam(14.0f + i * 2, 3.2f, -6.5f, 14.0f + i * 2, 5.4f, -6.5f, 0.8f, 0.8f);
        beam(14.0f + i * 2, 5.4f, -6.5f, 14.0f + i * 2, 10, -8, 0.25f, 0.25f);
    }
    useTexture(rustTex, 0.9f, 0.65f, 0.4f);
    beam(-31, 13, 6, 22, 13, 6, 0.45f, 0.45f);
    beam(-31, 14.5f, -5, 8, 14.5f, -5, 0.35f, 0.35f);
    beam(8, 14.5f, -5, 16, 9, -7, 0.35f, 0.35f);             // √‰»Ê» „ﬂ”Ê— „ œ·Ú
    beam(12, 10, -8, 22, 10, -8, 0.5f, 0.5f);
}

// ===================== ﬁ«⁄ «·»Õ— =====================
void Shipwreck::drawSeabed()
{
    // ’ŒÊ— €Ì— „‰ Ÿ„…
    glDisable(GL_TEXTURE_2D);
    float rocks[10][3] = { {-58,-18,5}, {-36,19,3}, {-16,18,2}, {30,19,3.5f}, {54,-22,6},
                           {8,-20,3}, {-30,-18,4}, {50,22,3}, {-64,16,3.5f}, {18,17,1.5f} };
    for (int r = 0; r < 10; r++) {
        float R = rocks[r][2];
        for (int i = 0; i < 5; i++) {
            glBegin(GL_QUAD_STRIP);
            for (int j = 0; j <= 9; j++)
                for (int k = 0; k <= 1; k++) {
                    float a = (i + k) * PI / 10, b = (j % 9) * 2 * PI / 9;
                    float d = R * (0.75f + 0.5f * hashf(r * 50 + (i + k) * 9 + j % 9));
                    float c = 0.2f + 0.08f * hashf(r + i);
                    glColor3f(c * 0.85f, c, c);
                    glNormal3f(cosf(a) * cosf(b), sinf(a), cosf(a) * sinf(b));
                    glVertex3f(spreadX(rocks[r][0]) + d * cosf(a) * cosf(b) * 1.3f,
                        d * sinf(a) * 0.7f, spreadZ(rocks[r][1]) + d * cosf(a) * sinf(b));
                }
            glEnd();
        }
    }

    // √·Ê«Õ ÊÕÿ«„ ⁄·Ï «·—„·
    useTexture(woodTex, 0.55f, 0.45f, 0.36f);
    for (int i = 0; i < 40; i++) {
        float x = -55 + 110 * hashf(i), z = (16 + 22 * hashf(i + 100)) * (i % 2 ? 1 : -1);
        if (i % 2 && x > -10 && x < 10) continue;       // ‰ —ﬂ ÿ—Ìﬁ «·»«»
        float a = hashf(i + 200) * 2 * PI, L = 2 + 4 * hashf(i + 300);
        float px = spreadX(x), pz = spreadZ(z);
        beam(px, 0.3f, pz, px + L * cosf(a), 0.3f + hashf(i + 7), pz + L * sinf(a), 0.4f, 0.25f);
    }

    // „—Ã«‰ „ ›—⁄
    glDisable(GL_TEXTURE_2D);
    for (int i = 0; i < 16; i++) {
        float x = -56 + 112 * hashf(i + 400), z = (17 + 15 * hashf(i + 500)) * (i % 2 ? 1 : -1);
        if (i % 2 && x > -12 && x < 12) continue;
        if (i % 3 == 0) glColor3f(0.6f, 0.2f, 0.25f);
        else if (i % 3 == 1) glColor3f(0.65f, 0.4f, 0.15f);
        else glColor3f(0.4f, 0.2f, 0.5f);
        x = spreadX(x);
        z = spreadZ(z);
        for (int b = 0; b < 6; b++) {
            float a = b * 1.05f, h = 1.5f + 2 * hashf(i * 6 + b);
            float tx = x + cosf(a), tz = z + sinf(a);
            beam(x, 0, z, tx, h, tz, 0.3f, 0.18f);
            beam(tx, h, tz, tx + cosf(a + 1), h + 1.2f, tz + sinf(a + 1), 0.18f, 0.05f);
            beam(tx, h, tz, tx + cosf(a - 1) * 0.5f, h + 1.6f, tz + sinf(a - 1) * 0.5f, 0.15f, 0.05f);
        }
    }

    for (int i = 0; i < 45; i++) {          // ’›«∆Õ „ ÿ«Ì—… ÕÊ· „ﬂ«‰ «·ﬂ”—
        float x = 22 + 24 * hashf(i + 600), z = -22 + 38 * hashf(i + 601);
        if (x < 30 && fabsf(z) < 12) continue;
        useTexture(rustTex, 0.7f, 0.55f, 0.42f);
        glPushMatrix();
        glTranslatef(spreadX(x), 0.3f, spreadZ(z));
        glRotatef(360 * hashf(i + 602), 0, 1, 0);
        glRotatef(35 * hashf(i + 603) - 17, 1, 0, 1);
        box(-1 - hashf(i), 1 + hashf(i + 1), -0.1f, 0.1f, -0.8f, 0.8f);
        glPopMatrix();
    }
    useTexture(metalTex, 0.45f, 0.45f, 0.35f);       // ÿÊ—»Ìœ ⁄·Ï «·—„·
    beam(-20, 0.9f, 29, -8, 0.6f, 34, 1.0f, 1.0f);
    beam(-8, 0.6f, 34, -5.5f, 0.5f, 35, 1.0f, 0.2f);

    // —Ê«”» —„·Ì…  œ›‰ √”›· «·ÂÌﬂ·
    glDisable(GL_TEXTURE_2D);
    for (int i = 0; i < 26; i++) {
        float x = -42 + 2.7f * i, side = (i % 2) ? 1.0f : -1.0f;
        if (side > 0 && x > -11 && x < 11) continue;
        glColor3f(0.36f, 0.33f, 0.24f);
        glPushMatrix();
        glTranslatef(x, -0.5f, side * (radiusAt(x) - 1.5f));
        glScalef(3.5f + 2 * hashf(i), 1.6f + 1.4f * hashf(i + 1), 2.5f);
        gluSphere(quad, 1.0f, 10, 7);
        glPopMatrix();
    }
}

// ===================== «·√Ã“«¡ «·„ Õ—ﬂ… =====================
// «·»«» ﬁÿ⁄… „‰Õ‰Ì… „‰ «·ÂÌﬂ· ° Ì‰“·ﬁ ⁄·Ï „ÕÊ— X
void Shipwreck::drawDoor()
{
    // ======================================================
    // «·€ÿ«¡ «·œ«∆—Ì «·⁄·ÊÌ: Ì»ﬁÏ Ÿ«Â—« ÊÀ«» « Ê·« Ì Õ—ﬂ „⁄ J
    // ======================================================
    glPushMatrix();
    glTranslatef(0, HULL_Y + RAD + 0.15f, 0);

    // «·ﬁ—’ «·„⁄œ‰Ì «·–Ì Ì€ÿÌ «·› Õ… «·⁄·ÊÌ…
    useTexture(metalTex, 0.65f, 0.62f, 0.52f);
    glPushMatrix();
    glRotatef(-90, 1, 0, 0);
    gluDisk(quad, 0, 3.2f, 40, 2);
    glPopMatrix();

    // «·Õ«›… «·Œ«—ÃÌ… «·’œ∆… ··€ÿ«¡ «·⁄·ÊÌ
    useTexture(rustTex, 0.75f, 0.48f, 0.28f);
    glPushMatrix();
    glRotatef(-90, 1, 0, 0);
    torus(3.2f, 0.28f);
    glPopMatrix();

    // „ﬁ»÷ «·€ÿ«¡ «·⁄·ÊÌ
    useTexture(metalTex, 0.8f, 0.75f, 0.6f);
    glPushMatrix();
    glRotatef(-90, 1, 0, 0);
    torus(1.0f, 0.16f);
    beam(-1.0f, 0, 0, 1.0f, 0, 0, 0.12f, 0.12f);
    beam(0, -1.0f, 0, 0, 1.0f, 0, 0.12f, 0.12f);
    glPopMatrix();

    // »—«€Ì „Ê“⁄… ÕÊ· «·€ÿ«¡ «·⁄·ÊÌ
    useTexture(rustTex, 0.5f, 0.4f, 0.3f);
    for (int i = 0; i < 8; i++) {
        float a = i * 2.0f * PI / 8.0f;
        glPushMatrix();
        glTranslatef(2.7f * cosf(a), 0.05f, 2.7f * sinf(a));
        gluSphere(quad, 0.12f, 8, 6);
        glPopMatrix();
    }
    glPopMatrix();

    // ======================================================
    // «·»«» «·Ã«‰»Ì «·√’·Ì: ÂÊ ÊÕœÂ «·–Ì Ì Õ—ﬂ ⁄‰œ «·÷€ÿ ⁄·Ï J
    // ======================================================
    useTexture(metalTex, 0.85f, 0.65f, 0.45f);
    for (float a = -47; a < 9.9f; a += 5.7f) {
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= 12; j++) {
            float x = -6.2f + j * 12.4f / 12 + doorSlide;
            for (int k = 0; k < 2; k++) {
                float b = (a + k * 5.7f) * DEG, r = RAD + 0.45f;
                glNormal3f(0, sinf(b), cosf(b));
                glTexCoord2f(x / 10, b);
                glVertex3f(x, HULL_Y + r * sinf(b), r * cosf(b));
            }
        }
        glEnd();
    }

    // œÊ·«» ﬁ›· «·»«» «·Ã«‰»Ì ÊÌ Õ—ﬂ „⁄Â
    useTexture(rustTex, 0.9f, 0.6f, 0.3f);
    glPushMatrix();
    glTranslatef(doorSlide, 5, sqrtf((RAD + 0.9f) * (RAD + 0.9f) - 9));
    glRotatef(doorSlide * 30, 0, 0, 1);
    torus(1.6f, 0.25f);
    beam(-1.6f, 0, 0, 1.6f, 0, 0, 0.18f, 0.18f);
    beam(0, -1.6f, 0, 0, 1.6f, 0, 0.18f, 0.18f);
    glPopMatrix();
}

void Shipwreck::drawMachines()
{
    //  —Ê” „ ‘«»ﬂ… ⁄·Ï Ãœ«— «·„ƒŒ—… «·œ«Œ·Ì
    float gz[] = { -1.5f, 4.9f }, gr[] = { 3.5f, 2.3f };
    int   gt[] = { 14, 10 };
    useTexture(metalTex, 0.8f, 0.6f, 0.35f);
    for (int k = 0; k < 2; k++) {
        glPushMatrix();
        glTranslatef(BREAK - 6, 6, gz[k]);
        glRotatef(-90, 0, 1, 0);
        glRotatef(k == 0 ? gearAngle : -gearAngle * 1.4f + 18, 0, 0, 1);
        torus(gr[k] - 0.3f, 0.45f);
        for (int i = 0; i < gt[k]; i++) {
            glPushMatrix();
            glRotatef(i * 360.0f / gt[k], 0, 0, 1);
            box(gr[k], gr[k] + 0.8f, -0.35f, 0.35f, -0.4f, 0.4f);
            if (i % 3 == 0) beam(0, 0, 0, gr[k], 0, 0, 0.25f, 0.25f);
            glPopMatrix();
        }
        beam(0, 0, -1, 0, 0, 1, 0.6f, 0.6f);
        glPopMatrix();
    }
    // „ﬂ«»” «·„Õ—ﬂ   Õ—ﬂ
    for (int i = 0; i < 4; i++) {
        float y = 5.8f + 0.9f * sinf(gearAngle * DEG * 3 + i * 1.6f);
        useTexture(metalTex, 0.8f, 0.8f, 0.82f);
        beam(14.0f + i * 2, y, -5.4f, 14.0f + i * 2, y + 1, -5.4f, 0.6f, 0.6f);
        beam(14.0f + i * 2, 3.2f, -5.4f, 14.0f + i * 2, y, -5.4f, 0.2f, 0.2f);
    }
    // œÊ·«» «· Õﬂ„
    useTexture(rustTex, 0.8f, 0.45f, 0.3f);
    glPushMatrix();
    glTranslatef(5, 6.5f, -7.5f);
    glRotatef(40 * sinf(time * 0.7f), 0, 0, 1);
    torus(1.4f, 0.18f);
    beam(-1.4f, 0, 0, 1.4f, 0, 0, 0.1f, 0.1f);
    beam(0, -1.4f, 0, 0, 1.4f, 0, 0.1f, 0.1f);
    glPopMatrix();

    // «·„—ÊÕ «‰ ⁄·Ï «·„ƒŒ—… «·„‰›’·… (‰›”  ÕÊÌ·«  drawStern)
    glPushMatrix();
    glTranslatef(37, -1.5f, -4);
    glRotatef(16, 0, 1, 0);
    glRotatef(22, 1, 0, 0);
    glRotatef(-5, 0, 0, 1);
    for (int s = -1; s <= 1; s += 2) {
        useTexture(metalTex, 0.75f, 0.58f, 0.3f);
        beam(12, HULL_Y - 1, s * 5.0f, 18.5f, HULL_Y - 1, s * 5.0f, 0.6f, 0.6f);
        glPushMatrix();
        glTranslatef(19, HULL_Y - 1, s * 5.0f);
        glRotatef(90, 0, 1, 0);
        // «· Ì«— «·„«∆Ì ÌÕ—ﬂ «·„—ÊÕ…: œÊ—«‰ »ÿÌ¡ Ê„ ﬁÿ⁄ „⁄  √—ÃÕ ··Œ·› √ÕÌ«‰«
        float t = time + (s < 0 ? 2.6f : 0.0f);        // ﬂ· „—ÊÕ… » ÊﬁÌ  „Œ ·›
        float drift = 14.0f * t + 22.0f * sinf(0.8f * t) + 8.0f * sinf(2.1f * t);
        glRotatef(drift * s, 0, 0, 1);
        gluSphere(quad, 1.0f, 12, 8);
        for (int i = 0; i < 4; i++) {
            if (s < 0 && i == 2) continue;          // ‘›—… „ﬂ”Ê—…
            glPushMatrix();
            glRotatef(i * 90.0f, 0, 0, 1);
            glTranslatef(2.4f, 0, 0);
            glRotatef(35, 1, 0, 0);
            glScalef(2.2f, 1.0f, 0.16f);
            gluSphere(quad, 1.0f, 12, 8);
            glPopMatrix();
        }
        glPopMatrix();
    }
    glPopMatrix();
}

void Shipwreck::drawLife()
{
    glDisable(GL_TEXTURE_2D);
    // √⁄‘«» »Õ—Ì…   „«Ì·
    for (int i = 0; i < 46; i++) {
        float x = -58 + 116 * hashf(i + 700);
        float z = (14.5f + 14 * hashf(i + 800)) * (i % 2 ? 1 : -1);
        if (i % 2 && x > -11 && x < 11) continue;
        float H = 3 + 5 * hashf(i + 900);
        x = spreadX(x);
        z = spreadZ(z);
        glColor3f(0.05f, 0.25f + 0.25f * hashf(i), 0.15f);
        glNormal3f(0, 0.5f, 1);
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= 7; j++) {
            float sway = sinf(time * 1.5f + i + j * 0.6f) * j * 0.18f;
            float w = 0.45f * (1 - j / 8.0f);
            glVertex3f(x + sway - w, H * j / 7, z);
            glVertex3f(x + sway + w, H * j / 7, z + sway * 0.3f);
        }
        glEnd();
    }
    // ”—» √”„«ﬂ ÌœÊ— ÕÊ· «·’«—Ì
    for (int i = 0; i < 28; i++) {
        float a = time * 0.35f + i * 0.13f + hashf(i) * 0.5f;
        float R = 24 + 7 * hashf(i + 30);
        float y = 29 + 8 * hashf(i + 40) + sinf(time + i);
        glPushMatrix();
        glTranslatef(R * cosf(a), y, R * sinf(a));
        glRotatef(-a * 180 / PI - 90, 0, 1, 0);
        glColor3f(0.5f, 0.65f, 0.7f);
        glPushMatrix();
        glScalef(1.1f, 0.4f, 0.22f);
        gluSphere(quad, 1.0f, 8, 6);
        glPopMatrix();
        float tail = 0.3f * sinf(time * 9 + i);
        glBegin(GL_TRIANGLES);
        glVertex3f(-0.9f, 0, 0);
        glVertex3f(-1.8f, 0.5f, tail);
        glVertex3f(-1.8f, -0.5f, tail);
        glEnd();
        glPopMatrix();
    }
}

// ›«‰Ê” ÿÊ«—∆ „⁄·ﬁ Ì √—ÃÕ: √Õ„— À„ √’›—
void Shipwreck::drawLamp()
{
    bool red = frameCounter < 30;
    float g = red ? 0.08f : 0.7f;
    GLfloat color[] = { 1.0f, g, 0.0f, 1.0f };
    GLfloat dim[] = { 0.2f, g * 0.2f, 0.0f, 1.0f };
    GLfloat none[] = { 0, 0, 0, 1 };

    glPushMatrix();
    glTranslatef(1, 13.4f, 0);
    glRotatef(10 * sinf(time * 1.4f), 1, 0, 0);
    GLfloat pos[] = { 0, -2.2f, 0, 1 };
    if (lightOn) {
        glLightfv(GL_LIGHT3, GL_POSITION, pos);
        glLightfv(GL_LIGHT3, GL_DIFFUSE, color);
        glLightfv(GL_LIGHT3, GL_AMBIENT, dim);
        glLightfv(GL_LIGHT3, GL_SPECULAR, color);
        glLightf(GL_LIGHT3, GL_CONSTANT_ATTENUATION, 0.8f);
        glLightf(GL_LIGHT3, GL_LINEAR_ATTENUATION, 0.02f / SCALE);
        glLightf(GL_LIGHT3, GL_QUADRATIC_ATTENUATION, 0.003f / (SCALE * SCALE));
        glEnable(GL_LIGHT3);
    }
    else glDisable(GL_LIGHT3);

    glDisable(GL_TEXTURE_2D);
    glColor3f(0.2f, 0.18f, 0.15f);
    beam(0, 0, 0, 0, -1.6f, 0, 0.08f, 0.08f);
    beam(0, -1.6f, 0, 0, -1.9f, 0, 0.2f, 0.7f);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, lightOn ? color : none);
    glTranslatef(0, -2.4f, 0);
    gluSphere(quad, 0.55f, 14, 10);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, none);
    glPopMatrix();
}

void Shipwreck::drawGlass()
{
    glDisable(GL_TEXTURE_2D);
    glColor4f(0.35f, 0.75f, 0.85f, 0.3f);
    for (int i = 0; i < NPORTS; i++)
        for (int side = -1; side <= 1; side += 2) {
            float z = side * sqrtf(RAD * RAD - (PORT_Y - HULL_Y) * (PORT_Y - HULL_Y));
            glPushMatrix();
            glTranslatef(PORTS[i], PORT_Y, z - side * 0.2f);
            gluDisk(quad, 0, PORT_R + 0.15f, 24, 1);
            glPopMatrix();
        }
}

// √‘⁄… «·‘„” «·‰«›–… „‰ ”ÿÕ «·„«¡ + ›ﬁ«⁄« 
void Shipwreck::drawSunRays()
{
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_TEXTURE_2D);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);        // „“Ã Ã„⁄Ì
    float rays[5][3] = { {-30,-6,8}, {-8,4,13}, {8,-2,7}, {24,8,10}, {40,-10,6} };
    for (int i = 0; i < 5; i++) {
        float x = rays[i][0], z = rays[i][1], w = rays[i][2];
        float al = 0.028f + 0.008f * sinf(time * 0.8f + i * 2);
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= 20; j++) {
            float a = j * 2 * PI / 20;
            glColor4f(0.5f, 0.8f, 1.0f, al);
            glVertex3f(x + 8 + w * 0.3f * cosf(a), 70, z + w * 0.3f * sinf(a));
            glColor4f(0.3f, 0.6f, 0.9f, 0.0f);
            glVertex3f(x + w * cosf(a), 1, z + w * sinf(a));
        }
        glEnd();
    }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glPointSize(3.0f);
    glEnable(GL_POINT_SMOOTH);
    glBegin(GL_POINTS);
    glColor4f(0.8f, 0.95f, 1.0f, 0.55f);
    for (int i = 0; i < 120; i++) {
        float y = fmodf(hashf(i) * 45 + time * (1.5f + 2 * hashf(i + 1)), 45.0f);
        glVertex3f(-45 + 90 * hashf(i + 2) + sinf(time + i) * 0.5f, y + 17,
            -12 + 24 * hashf(i + 3));
    }
    glEnd();
}

// ===================== «·—”„ «·—∆Ì”Ì =====================
void Shipwreck::draw()
{
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glPushMatrix();

    if (!glIsEnabled(GL_LIGHTING)) {
        GLfloat ambient[] = { 0.55f, 0.65f, 0.75f, 1.0f };
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);
        glEnable(GL_LIGHTING);
    }
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);
    glDisable(GL_CULL_FACE);

    // ÷»«» „«∆Ì Ì⁄ÿÌ ⁄„ﬁ« ° »·Ê‰ Œ·›Ì… «·„‘Âœ ‰›”Â«
    if (!glIsEnabled(GL_FOG)) {
        GLfloat water[4];
        glGetFloatv(GL_COLOR_CLEAR_VALUE, water);
        glFogi(GL_FOG_MODE, GL_LINEAR);
        glFogfv(GL_FOG_COLOR, water);
        glFogf(GL_FOG_START, 50.0f);
        glFogf(GL_FOG_END, 330.0f);
        glEnable(GL_FOG);
    }

    glScalef(SCALE, SCALE, SCALE);
    glTranslatef(-CENTER_X, 0, -CENTER_Z);

    drawLife();                     // „” ÊÌ… ⁄·Ï «·—„· »œÊ‰ „Ì·«‰

    glTranslatef(0, LIFT, 0);
    glRotatef(TILT, 1, 0, 0);

    drawLamp();
    glCallList(staticList);
    drawDoor();
    drawMachines();

    // «·‘›«› Ìı—”„ ›Ì «·‰Â«Ì… »œÊ‰ ﬂ «»… «·⁄„ﬁ
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    drawGlass();
    // drawSunRays();

    glPopMatrix();
    glPopAttrib();                  // Ì⁄Ìœ ﬂ· «·≈⁄œ«œ«  ÊÌÿ›∆ GL_LIGHT3
}

// ===================== «· ’«œ„ =====================
// „‰ «·≈Õœ«ÀÌ«  «·„Õ·Ì… ≈·Ï ≈Õœ«ÀÌ«  «·⁄«·„ »⁄œ «· ﬂ»Ì—
static float worldX(float x) { return ORIGIN_X + (x - CENTER_X) * SCALE; }
static float worldY(float y) { return ORIGIN_Y + y * SCALE; }
static float worldZ(float z) { return ORIGIN_Z + (z - CENTER_Z) * SCALE; }

void Shipwreck::add(Camera& cam, float x0, float x1, float y0, float y1, float z0, float z1)
{
    cam.addCollider(worldX(x0), worldX(x1), worldY(y0), worldY(y1),
        worldZ(z0), worldZ(z1));
}

void Shipwreck::registerColliders(Camera& cam)
{
    if (registered) return;
    registered = true;

    // «·„ﬁœ„… «·„” œÌ—…: „’„ … »ﬁÿ⁄ „ œ—Ã…
    add(cam, -46, -42, 0, 19, -7, 7);
    add(cam, -42, -37, 0, 19, -9.5f, 9.5f);
    add(cam, -37, -32, 0, 19, -11, 11);

    add(cam, -32, 27, 0, 19, -11.5f, -9.6f);        // «·Ã«‰» «·Œ·›Ì
    add(cam, -32, -6, 0, 19, 9.6f, 11.5f);          // Ì”«— «·»«» «·Ã«‰»Ì
    add(cam, 6, 27, 0, 19, 9.6f, 11.5f);            // Ì„Ì‰ «·»«» «·Ã«‰»Ì
    add(cam, -6, 6, 9.5f, 19, 9.6f, 11.5f);         // ›Êﬁ › Õ… «·»«» «·Ã«‰»Ì

    //  ’«œ„ «·”ﬁ› „Õ›ÊŸ° „⁄ ≈÷«›… «·Ã“¡ «·√Ê”ÿ ›Êﬁ › Õ… «·€ÿ«¡ «·⁄·ÊÌ
    add(cam, -32, -3.5f, 14.5f, 19, -11.5f, 11.5f);
    add(cam, 3.5f, 27, 14.5f, 19, -11.5f, 11.5f);
    add(cam, -3.5f, 3.5f, 14.5f, 19, -11.5f, -3.5f);
    add(cam, -3.5f, 3.5f, 14.5f, 19, 3.5f, 11.5f);
    add(cam, -3.5f, 3.5f, 14.5f, 19, -3.5f, 3.5f); // Ì„‰⁄ «·’⁄Êœ „‰ «·› Õ… «·⁄·ÊÌ…

    add(cam, 23, 30, 0, 19, -11.5f, 11.5f);         // Ãœ«— «·ﬂ”— Ê«· —Ê”

    float walls[] = { -16, 10 };                    // «·Õ«Ã“«‰
    for (int k = 0; k < 2; k++) {
        add(cam, walls[k] - 0.4f, walls[k] + 0.4f, 0, 19, -10, -5);
        add(cam, walls[k] - 0.4f, walls[k] + 0.4f, 0, 19, 5, 10);
    }
    add(cam, -32, -20, 0, 7, -9.6f, -7);            // «·ÿÊ—»Ìœ« 
    add(cam, -27, -23, 0, 6, 6, 9.6f);              // «·’‰«œÌﬁ
    add(cam, -9, 7, 0, 8, -9.6f, -8);               // ·ÊÕ… «· Õﬂ„
    add(cam, -7.2f, -6.8f, 0, 19, -2.7f, -2.3f);    // ⁄„Êœ «·„‰Ÿ«—
    add(cam, 13, 21, 0, 8, -9.6f, -6);              // «·„Õ—ﬂ

    // «·„ƒŒ—… «·„‰›’·… (À·«À ﬁÿ⁄   »⁄ „Ì·«‰Â«)
    add(cam, 37, 43, 0, 19, -14, 2);
    add(cam, 43, 49, 0, 16, -15, 0);
    add(cam, 49, 58, 0, 14, -16, -2);

    // «· ’«œ„ «·„ Õ—ﬂ Œ«’ »«·»«» «·Ã«‰»Ì ›ﬁÿ
    doorCollider = cam.addCollider(worldX(-6), worldX(6), worldY(0), worldY(9.5f),
        worldZ(9.6f), worldZ(12.0f), true);
}


