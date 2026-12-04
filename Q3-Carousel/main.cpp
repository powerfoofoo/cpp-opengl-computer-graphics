#include <iostream>
#include <cmath>
#include <vector>
#include <cstdlib>
#include <string> // Added for text

#ifdef __APPLE__
  #include <GLUT/glut.h>
#else
  #include <GL/glut.h>
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

using namespace std;

// --- Global State ---
float gTime = 0.0f;
float rideTime = 0.0f;
float carouselAngle = 0.0f;
bool isRotating = true;
float rotationSpeed = 0.5f;

// Camera
float camAngleY = 0.0f;
float camPitch  = 20.0f;
float camDist   = 65.0f;
int lastMouseX, lastMouseY;
bool isDragging = false;

// Texture IDs
GLuint textureID;
GLuint baseTexID; // panels texture
GLuint discoTexID; // disco floor

// --- Colors ---
const float GOLD[]       = { 0.85f, 0.65f, 0.1f };
const float ROYAL_BLUE[] = { 0.0f, 0.2f, 0.7f };
const float CANDY_RED[]  = { 0.9f, 0.1f, 0.4f };
const float WHITE[]      = { 0.9f, 0.9f, 0.9f };
const float POLE_RADIUS  = 0.15f;
const float HOOF_COLOR[] = { 0.2f, 0.1f, 0.05f };
const float SADDLE_BROWN[] = { 0.6f, 0.3f, 0.1f };

// --------------------------------------------------------
// 1. TEXTURE & MATERIAL SETUP
// --------------------------------------------------------
#define TEX_SIZE 64

void makeWoodTexture() {
    GLubyte image[TEX_SIZE][TEX_SIZE][3];
    for (int i = 0; i < TEX_SIZE; i++) {
        for (int j = 0; j < TEX_SIZE; j++) {
            int noise = rand() % 30;
            int plank = (i % 8 == 0) ? 0 : 1;
            if(plank) {
                image[i][j][0] = 160 + noise;
                image[i][j][1] = 100 + noise;
                image[i][j][2] = 50 + noise;
            } else {
                image[i][j][0] = 80;
                image[i][j][1] = 50;
                image[i][j][2] = 20;
            }
        }
    }
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, TEX_SIZE, TEX_SIZE, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
}

void makeBaseTexture() {
    const int w = 64; const int h = 64;
    GLubyte image[h][w][3];
    for (int i = 0; i < w; i++) {
        for (int j = 0; j < h; j++) {
            bool isStripe = (i % 8 < 2);
            if (isStripe) {
                image[j][i][0] = 255;
                image[j][i][1] = 215;
                image[j][i][2] = 0;
            } else {
                image[j][i][0] = 220;
                image[j][i][1] = 20;
                image[j][i][2] = 40;
            }
        }
    }
    glGenTextures(1, &baseTexID);
    glBindTexture(GL_TEXTURE_2D, baseTexID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
}

void resetEmission() {
    GLfloat no_emission[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT, GL_EMISSION, no_emission);
}

void setShinyMaterial(const float color[3]) {
    resetEmission();
    GLfloat mat_ambient[] = { color[0]*0.4f, color[1]*0.4f, color[2]*0.4f, 1.0f };
    GLfloat mat_diffuse[] = { color[0], color[1], color[2], 1.0f };
    GLfloat mat_specular[] = { 0.8f, 0.8f, 0.8f, 1.0f };
    GLfloat mat_shininess[] = { 60.0f };
    glMaterialfv(GL_FRONT, GL_AMBIENT, mat_ambient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, mat_specular);
    glMaterialfv(GL_FRONT, GL_SHININESS, mat_shininess);
    glColor3fv(color);
}

void setMetalMaterial(const float color[3]) {
    resetEmission();
    GLfloat mat_ambient[] = {
        color[0]*0.3f, color[1]*0.3f, color[2]*0.3f, 1.0f
        };
    GLfloat mat_diffuse[] = {
        color[0], color[1], color[2], 1.0f
        };
    GLfloat mat_specular[] = {
        1.0f, 0.9f, 0.7f, 1.0f
        };
    GLfloat mat_shininess[] = { 90.0f };
    glMaterialfv(GL_FRONT, GL_AMBIENT, mat_ambient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, mat_specular);
    glMaterialfv(GL_FRONT, GL_SHININESS, mat_shininess);
    glColor3fv(color);
}

void setGlowingMaterial(const float color[3]) {
    GLfloat mat_emission[] = {
        color[0], color[1], color[2], 1.0f };
    GLfloat no_light[] = {
        0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT, GL_EMISSION, mat_emission);
    glMaterialfv(GL_FRONT, GL_SPECULAR, no_light);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, no_light);
    glColor3fv(color);
}

// --------------------------------------------------------
// 2. GEOMETRY HELPERS
// --------------------------------------------------------
void drawCylinder(float radius, float length) {
    GLUquadric* q = gluNewQuadric();
    gluCylinder(q, radius, radius, length, 32, 1);
    glPushMatrix(); glTranslatef(0,0,length);
    gluDisk(q, 0, radius, 32, 1); glPopMatrix();
    glPushMatrix(); glRotatef(180, 1, 0, 0);
    gluDisk(q, 0, radius, 32, 1); glPopMatrix();
    gluDeleteQuadric(q);
}

void drawBellRoof(float baseRadius, float height) {
    int slices = 40; int stacks = 10;
    for (int i = 0; i < slices; ++i) {
        float theta1 = (float)i / slices * 2.0f * M_PI;
        float theta2 = (float)(i + 1) / slices * 2.0f * M_PI;
        if (i % 2 == 0) setShinyMaterial(CANDY_RED);
        else setShinyMaterial(WHITE);
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= stacks; ++j) {
            float t = (float)j / stacks;
            float r = baseRadius * (1.0f - pow(t, 0.7f));
            float y = height * t;
            glNormal3f(cos(theta1), 0.5f, sin(theta1));
            glVertex3f(r * cos(theta1), y, r * sin(theta1));
            glNormal3f(cos(theta2), 0.5f, sin(theta2));
            glVertex3f(r * cos(theta2), y, r * sin(theta2));
        }
        glEnd();
    }
}

void drawScallopedValance(float radius, int count) {
    float angleStep = 2.0f * M_PI / count;
    for (int i = 0; i < count; ++i) {
        float theta = i * angleStep;
        glPushMatrix();
        glRotatef(-theta * 180/M_PI, 0, 1, 0);
        glTranslatef(radius, 0, 0);
        glRotatef(90, 0, 1, 0);
        setShinyMaterial(ROYAL_BLUE);
        glBegin(GL_POLYGON);
        for(int k=0; k<=180; k+=10) {
            float a = k * M_PI / 180.0f;
            glNormal3f(0, 0, 1);
            glVertex3f(2.0f * cos(a), -1.5f * sin(a), 0);
        }
        glEnd();
        setMetalMaterial(GOLD); glLineWidth(2.0f);
        glBegin(GL_LINE_STRIP);
        for(int k=0; k<=180; k+=10) {
            float a = k * M_PI / 180.0f;
            glVertex3f(2.05f * cos(a), -1.55f * sin(a), 0.05f);
        }
        glEnd();
        glPopMatrix();
    }
}

void drawFancyFinial() {
    setMetalMaterial(GOLD);
    glPushMatrix();
    glRotatef(-90, 1, 0, 0);
    glutSolidTorus(0.5f, 1.0f, 10, 20);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(0, 1.0f, 0);
    glutSolidSphere(1.2f, 20, 20);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(0, 2.0f, 0);
    glRotatef(-90, 1, 0, 0);
    drawCylinder(0.2f, 2.0f);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(0, 4.0f, 0);
    glutSolidSphere(0.4f, 10, 10);
    glPopMatrix();
}


void drawFlag(const float color[3]) {
    setMetalMaterial(GOLD);

    // 1. Draw the Pole (Pointing Up)
    glPushMatrix();
    glRotatef(-90, 1, 0, 0);
    drawCylinder(0.05f, 1.8f);
    glPopMatrix();

    setShinyMaterial(color);

    // 2. Setup Flag Position
    glPushMatrix();
    // Move to top of pole and slightly outward
    glTranslatef(0.05f, 1.35f, 0.0f);
    // Rotate so X-axis points outward along the flag length, Z is depth
    glRotatef(90, 0, 1, 0);
    // Scale: Longer width (1.6), standard height (1.0), DON'T flatten Z (1.0)
    glScalef(1.6f, 1.0f, 1.0f);

    // 3. Draw Wavy Mesh
    int segments = 30; // How many "slices" the flag has. More = smoother wave.
    float width = 1.0f; // Normalized width
    float height = 0.8f; // Total height
    float segmentW = width / segments;

    // Use QUAD_STRIP to connect vertical slices smoothly
    glBegin(GL_QUAD_STRIP);
    for(int i = 0; i <= segments; i++) {
        // Current X position along flag (0.0 to 1.0)
        float x = i * segmentW;

        //--- Wave Math ---
        // Wave parameters
        float frequency = 5.0f; // How many ripples fit on the flag
        float speed = 4.0f;     // How fast waves move
        float amplitude = 0.1f; // How deep the waves are

        // Calculate angle based on position (x) and time
        float angle = x * frequency - gTime * speed;

        // Dampening: Make waves smaller near pole (x=0), bigger at tip (x=1) for realism
        float dampening = x * 0.5f + 0.2f;

        // Calculate Z offset (depth) using sine
        float z = dampening * amplitude * sin(angle);

        // Calculate Normal vector for lighting so curves look round.
        // The normal tilt depends on the cosine (derivative of sine).
        float nx = -cos(angle) * frequency * dampening * amplitude;
        glNormal3f(nx, 0.0f, 1.0f); // Crude but effective normal approximation

        // Draw top vertex of slice
        glVertex3f(x, height/2.0f, z);
        // Draw bottom vertex of slice
        glVertex3f(x, -height/2.0f, z);
    }
    glEnd();

    glPopMatrix();
}

void drawCandyCanePole(float radius, float height) {
    setShinyMaterial(WHITE);
    glPushMatrix();
    glRotatef(-90, 1, 0, 0);
    drawCylinder(radius, height);
    glPopMatrix();
    setShinyMaterial(CANDY_RED);
    float stripeRadius = radius * 1.02f;
    float stripeThickness = radius * 0.4f;
    int twists = (int)(height / 2.0f);
    if (twists < 3) twists = 3;
    int segments = 40 * twists;
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segments; ++i) {
        float t = (float)i / segments;
        float angle = t * twists * 2.0f * M_PI;
        float y = t * height;
        float x = stripeRadius * cos(angle);
        float z = stripeRadius * sin(angle);
        glNormal3f(cos(angle), 0.0f, sin(angle));
        glVertex3f(x, y - stripeThickness/2.0f, z);
        glVertex3f(x, y + stripeThickness/2.0f, z);
    }
    glEnd();
}

void drawHorse(const float bodyColor[3]) {
    // 1. MAIN BODY (Torso)
    // Sets the material color (white or gold)
    setShinyMaterial(bodyColor);
    glPushMatrix();
    // Stretches a sphere to make it oval-shaped (Longer X, flatter Y/Z)
    glScalef(1.4f, 0.7f, 0.6f);
    glutSolidSphere(0.5f, 20, 20);
    glPopMatrix();

    // 2. SADDLE BLANKET
    // Sets color to Red
    setShinyMaterial(CANDY_RED);
    glPushMatrix();
    // Moves it slightly up so it sits on top of the back
    glTranslatef(0.0f, 0.1f, 0.0f);
    // Scales a cube to be flat and wide
    glScalef(0.8f, 0.6f, 0.65f);
    glutSolidCube(1.0f);
    glPopMatrix();

    // 3. SADDLE (Leather Seat)
    // Sets color to Brown
    setShinyMaterial(SADDLE_BROWN);
    glPushMatrix();
    // Moves it higher, on top of the blanket
    glTranslatef(0.0f, 0.35f, 0.0f);
    // Creates a small, rounded seat shape
    glScalef(0.5f, 0.3f, 0.5f);
    glutSolidSphere(0.5f, 16, 16);
    glPopMatrix();

    // 4. NECK
    setShinyMaterial(bodyColor);
    glPushMatrix();
    // Moves forward (0.6) and up (0.5) to where the neck starts
    glTranslatef(0.6f, 0.5f, 0.0f);
    // Angles the neck upwards (-50 degrees around Z axis)
    glRotatef(-50, 0, 0, 1);
    // Stretches a sphere into a long neck shape
    glScalef(0.4f, 0.8f, 0.35f);
    glutSolidSphere(0.5f, 20, 20);
    glPopMatrix();

    // 5. HEAD
    glPushMatrix();
    // Moves to the tip of the neck
    glTranslatef(1.0f, 1.1f, 0.0f);
    // Tilts the head slightly down (20 degrees)
    glRotatef(20, 0, 0, 1);
    // Shapes the head (longer snout)
    glScalef(0.5f, 0.35f, 0.3f);
    glutSolidSphere(0.5f, 20, 20);
    glPopMatrix();

    // 6. EARS
    // Left Ear
    glPushMatrix();
    glTranslatef(0.85f, 1.35f, 0.15f); // Position on top left of head
    glRotatef(-20, 1,0,0); // Tilt outward
    glutSolidCone(0.08f, 0.2f, 10, 2); // Cone shape
    glPopMatrix();

    // Right Ear
    glPushMatrix();
    glTranslatef(0.85f, 1.35f, -0.15f); // Position on top right
    glRotatef(20, 1,0,0); // Tilt outward
    glutSolidCone(0.08f, 0.2f, 10, 2);
    glPopMatrix();

    // 7. MANE (Hair on neck)
    setMetalMaterial(GOLD);
    glPushMatrix();
    glTranslatef(0.7f, 0.8f, 0.0f); // Position along the neck
    glRotatef(-50, 0, 0, 1); // Match neck rotation
    glScalef(0.15f, 0.7f, 0.05f); // Thin strip
    glutSolidCube(1.0f);
    glPopMatrix();

    // 8. TAIL
    glPushMatrix();
    glTranslatef(-0.7f, 0.1f, 0.0f); // Move to the back/butt
    glRotatef(-45, 0, 0, 1); // Angle it down/out
    glScalef(0.6f, 0.2f, 0.1f); // Stretch sphere into tail shape
    glutSolidSphere(0.5f, 16, 16);
    glPopMatrix();

    // 9. LEGS
    float legLen = 0.7f; float legW = 0.1f;

    // This is a "Lambda" function (a mini helper function inside this function)
    // It draws one leg based on position (x, z) and rotation angle
    auto drawLeg = [&](float x, float zOffset, float angle) {
        glPushMatrix();
        glTranslatef(x, -0.2f, zOffset); // Move to hip/shoulder position
        glRotatef(angle, 0, 0, 1); // Swing leg forward or back
        glRotatef(90, 1, 0, 0); // Rotate cylinder to point DOWN

        // Draw the main leg part
        setShinyMaterial(bodyColor);
        drawCylinder(legW, legLen);

        // Draw the Hoof at the bottom
        glTranslatef(0, 0, legLen); // Move to end of leg
        setShinyMaterial(HOOF_COLOR);
        drawCylinder(legW * 1.2f, 0.15f); // Wider, short cylinder for hoof
        glPopMatrix();
    };

    // Draw Front Legs (Angled forward -45 degrees)
    drawLeg(0.5f,  0.25f, -45.0f); // Left Front
    drawLeg(0.5f, -0.25f, -45.0f); // Right Front

    // Draw Back Legs (Angled backward -25 degrees)
    drawLeg(-0.5f,  0.25f, -25.0f); // Left Back
    drawLeg(-0.5f, -0.25f, -25.0f); // Right Back
}


// UPDATED: Crisp White & Peach Floor
void makeDiscoTexture() {
    const int w = 64; const int h = 64;
    GLubyte image[h][w][3];
    int tileSize = 8;

    for (int i = 0; i < w; i++) {
        for (int j = 0; j < h; j++) {
            int tileX = i / tileSize;
            int tileY = j / tileSize;

            if ((tileX + tileY) % 2 == 0) {
                // COLOR 1: Pure White (Crisp and clean)
                image[j][i][0] = 255;
                image[j][i][1] = 255;
                image[j][i][2] = 255;
            } else {
                // COLOR 2: Lovely Peach
                image[j][i][0] = 255; // Red
                image[j][i][1] = 200; // Green (High green makes it pastel)
                image[j][i][2] = 160; // Blue (Lower blue makes it orange/peach)
            }
        }
    }
    glGenTextures(1, &discoTexID);
    glBindTexture(GL_TEXTURE_2D, discoTexID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
}


// Helper to draw text
void drawTextString(float x, float y, void *font, const char* text) {
    glRasterPos2f(x, y);
    while (*text) {
        glutBitmapCharacter(font, *text);
        text++;
    }
}

// Draws the Banner and HUD
void drawOverlays() {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 1000, 0, 800);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    // HUD
    glColor3f(1.0f, 1.0f, 0.0f);
    drawTextString(20, 150, GLUT_BITMAP_HELVETICA_18, "CONTROLS:");
    glColor3f(1.0f, 1.0f, 1.0f);
    drawTextString(20, 120, GLUT_BITMAP_HELVETICA_18, "[SPACE] : Start / Stop");
    drawTextString(20, 95, GLUT_BITMAP_HELVETICA_18, "[D] : Change Direction");
    drawTextString(20, 70, GLUT_BITMAP_HELVETICA_18, "[W / S] : Zoom In / Out");
    drawTextString(20, 45, GLUT_BITMAP_HELVETICA_18, "[Mouse] : Rotate View");

    glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
    glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW);
}

void drawBaseOrnament() {
    setMetalMaterial(GOLD);
    glPushMatrix();
    glScalef(1.2f, 0.9f, 0.3f);
    glutSolidSphere(0.5f, 16, 16);
    glPopMatrix();
    setShinyMaterial(ROYAL_BLUE);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.2f);
    glScalef(0.5f, 0.6f, 0.2f);
    glutSolidSphere(0.4f, 12, 12);
    glPopMatrix();
    setMetalMaterial(GOLD);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.35f);
    glutSolidSphere(0.15f, 8, 8);
    glPopMatrix();
}

void drawGoldRailing(float radius) {
    setMetalMaterial(GOLD);
    int posts = 16;
    for(int i=0; i<posts; i++) {
        float a = i * (2*M_PI/posts);
        glPushMatrix();
        glTranslatef(radius * cos(a), 0.5f, radius * sin(a));
        glRotatef(-90, 1, 0, 0);
        drawCylinder(0.05f, 1.2f);
        glPopMatrix();
    }
    glPushMatrix();
    glTranslatef(0, 1.5f, 0);
    glRotatef(-90, 1, 0, 0);
    glutSolidTorus(0.05f, radius, 8, 40);
    glPopMatrix();
}

// --------------------------------------------------------
// 3. DRAW CAROUSEL
// --------------------------------------------------------
void drawCarousel() {
    float floorRadius = 14.0f;
    float floorHeight = 10.0f;
    float roofBaseHeight = 18.0f;
    glPushMatrix();
    glRotatef(carouselAngle, 0.0f, 1.0f, 0.0f);

    // --- CENTRAL PILLAR ---
    glPushMatrix();
        glRotatef(-90, 1, 0, 0);
        setMetalMaterial(GOLD);
        drawCylinder(4.0f, 2.0f);
        glTranslatef(0,0,2.0f);
        setShinyMaterial(ROYAL_BLUE);
        float octRadius = 3.5f;
        float panelWidth = 2.8f;
        for(int i=0; i<8; i++) {
            glPushMatrix();
            glRotatef(i * 45.0f, 0, 0, 1);
            glTranslatef(octRadius, 0, 0);
            glScalef(0.2f, panelWidth, 21.0f);
            glutSolidCube(1.0f);
            glPopMatrix();
        }
        drawCylinder(3.4f, 21.0f);
        glTranslatef(0,0,21.0f);
        setMetalMaterial(GOLD);
        drawCylinder(4.0f, 2.0f);
    glPopMatrix();

    // === FLOORS ===
    // 1. Wood Floor
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, textureID);
    setShinyMaterial(WHITE);
    GLUquadric* q = gluNewQuadric();
    gluQuadricTexture(q, GL_TRUE);
    glPushMatrix();
    glRotatef(-90, 1, 0, 0);
    gluDisk(q, 0, floorRadius, 32, 4);
    glPopMatrix();
    glDisable(GL_TEXTURE_2D);

    // 2. Bottom Cap
    setShinyMaterial(CANDY_RED);
    glPushMatrix();
    glTranslatef(0.0f, -0.01f, 0.0f);
    glRotatef(-90, 1, 0, 0);
    gluDisk(q, 0, floorRadius, 32, 1);
    glPopMatrix();

    // 3. Textured Side Wall
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, baseTexID);
    setShinyMaterial(WHITE);
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glScalef(8.0f, 1.0f, 1.0f);
    glMatrixMode(GL_MODELVIEW);
    GLUquadric* qBase = gluNewQuadric();
    gluQuadricTexture(qBase, GL_TRUE);
    glPushMatrix();
    glRotatef(-90, 1, 0, 0);
    gluCylinder(qBase, floorRadius, floorRadius, 1.0f, 64, 1);
    glPopMatrix();
    gluDeleteQuadric(qBase);
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW); // Reset texture matrix
    glDisable(GL_TEXTURE_2D);

    // 4. Gold Trim Rings
    setMetalMaterial(GOLD);
    glPushMatrix();
    glTranslatef(0.0f, 0.05f, 0.0f);
    glRotatef(-90, 1, 0, 0);
    glutSolidTorus(0.08f, floorRadius + 0.05f, 8, 64);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(0.0f, 0.95f, 0.0f);
    glRotatef(-90, 1, 0, 0);
    glutSolidTorus(0.08f, floorRadius + 0.05f, 8, 64);
    glPopMatrix();

    // 5. Ornaments
    int numOrnaments = 12;
    for(int i=0; i<numOrnaments; i++) {
        float angle = i * (2.0f * M_PI / numOrnaments);
        float x = (floorRadius + 0.2f) * cos(angle);
        float z = (floorRadius + 0.2f) * sin(angle);
        glPushMatrix(); glTranslatef(x, 0.5f, z);
        glRotatef(-angle * 180.0f/M_PI, 0, 1, 0);
        drawBaseOrnament();
        glPopMatrix();
    }

    // Top Floor Setup
    glPushMatrix(); glTranslatef(0, floorHeight, 0);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, textureID);
    setShinyMaterial(WHITE);
    glPushMatrix(); glRotatef(-90, 1, 0, 0);
    gluDisk(q, 0, floorRadius, 32, 4);
    glPopMatrix();
    glDisable(GL_TEXTURE_2D);
    setShinyMaterial(ROYAL_BLUE);
    glPushMatrix();
    glTranslatef(0, -0.1f, 0);
    glRotatef(-90, 1, 0, 0);
    gluDisk(q, 0, floorRadius, 32, 4);
    glPopMatrix();
    drawGoldRailing(floorRadius - 0.5f);
    glPopMatrix();

    // === POLES & HORSES (UPDATED TO USE rideTime) ===
    int numHorses = 8;
    for (int i = 0; i < numHorses; i++) {
        float a = i * (2 * M_PI / numHorses);
        float x = (floorRadius - 3.0f) * cos(a);
        float z = (floorRadius - 3.0f) * sin(a);
        glPushMatrix(); glTranslatef(x, 0, z);
        drawCandyCanePole(POLE_RADIUS, 18.5f);
        glPopMatrix();
        // UPDATED: rideTime
        float yOffset = sin(rideTime * 3.0f + i);
        float y = 2.5f + yOffset * 0.5f; float rockAngle = yOffset * 10.0f;
        glPushMatrix(); glTranslatef(x, y, z);
        glRotatef(-a * 180 / M_PI, 0, 1, 0);
        glRotatef(-90, 0, 1, 0);
        glRotatef(rockAngle, 0, 0, 1);
        drawHorse(WHITE);
        glPopMatrix();
    }
    for (int i = 0; i < numHorses; i++) {
        float a = (i + 0.5f) * (2 * M_PI / numHorses);
        float x = (floorRadius - 3.0f) * cos(a); float z = (floorRadius - 3.0f) * sin(a);
        glPushMatrix();
        glTranslatef(x, floorHeight, z);
        drawCandyCanePole(POLE_RADIUS, 8.5f); glPopMatrix();
        // UPDATED: rideTime
        float yOffset = sin(rideTime * 3.0f + i + M_PI);
        float y = floorHeight + 2.5f + yOffset * 0.5f;
        float rockAngle = yOffset * 10.0f;
        glPushMatrix();
        glTranslatef(x, y, z);
        glRotatef(-a * 180 / M_PI, 0, 1, 0);
        glRotatef(-90, 0, 1, 0);
        glRotatef(rockAngle, 0, 0, 1);
        drawHorse(GOLD);
        glPopMatrix();
    }

    // === ROOF & ORNAMENTS ===
    glTranslatef(0.0f, roofBaseHeight, 0.0f);
    drawBellRoof(floorRadius + 2.5f, 9.0f);
    int numScallops = 16;
    drawScallopedValance(floorRadius + 2.0f, numScallops);
    glPushMatrix();
    glTranslatef(0, 9.0f, 0);
    drawFancyFinial();
    glPushMatrix();
    glTranslatef(0, 4.2f, 0);
    glScalef(1.5f, 1.5f, 1.5f);
    drawFlag(CANDY_RED);
    glPopMatrix();
    glPopMatrix();
    int numLights = numScallops;
    int animationStep = (int)(gTime * 6.0f); // Use gTime for always-on lights
    for (int i = 0; i < numLights; i++) {
        float a = (i + 0.5f) * (2 * M_PI / numLights);
        float lx = (floorRadius + 2.0f) * cos(a); float lz = (floorRadius + 2.0f) * sin(a);
        bool lightOn = ((i + animationStep) % 2 == 0);
        if(lightOn) setGlowingMaterial(GOLD); else setGlowingMaterial(ROYAL_BLUE);
        glPushMatrix();
        glTranslatef(lx, 0.0f, lz);
        glutSolidSphere(0.4f, 12, 12);
        glPopMatrix();
    }
    resetEmission();
    glPopMatrix();
}

// --------------------------------------------------------
// 4. HUD / TEXT RENDERING
// --------------------------------------------------------
void drawText(float x, float y, const char* text) {
    glRasterPos2f(x, y);
    while (*text) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *text);
        text++;
    }
}

void drawHUD() {
    // Switch to 2D Orthographic Projection
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 1000, 0, 800); // Screen size match
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_LIGHTING); // No lights for text
    glDisable(GL_DEPTH_TEST); // Always on top

    glColor3f(1.0f, 1.0f, 0.0f); // Yellow Text

    // Draw Controls
    drawText(20, 760, "CONTROLS:");
    glColor3f(1.0f, 1.0f, 1.0f); // White Text
    drawText(20, 730, "[SPACE] : Start / Stop Ride");
    drawText(20, 705, "[D] : Change Rotation Direction");
    drawText(20, 680, "[W / S] : Zoom In / Out");
    drawText(20, 655, "[Mouse] : Rotate View");

    // Restore 3D Perspective
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

// --------------------------------------------------------
// 5. MAIN DISPLAY
// --------------------------------------------------------
static void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Camera
    float radTheta = camAngleY * (M_PI / 180.0f);
    float radPhi = camPitch * (M_PI / 180.0f);
    gluLookAt(camDist * cos(radPhi) * sin(radTheta), camDist * sin(radPhi), camDist * cos(radPhi) * cos(radTheta), 0.0, 15.0, 0.0, 0.0, 1.0, 0.0);

    // Lights
    float lightPos0[] = { 40.0f, 60.0f, 30.0f, 1.0f };
    float lightColor0[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos0);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightColor0);
    float lightPos1[] = { -40.0f, 20.0f, -40.0f, 1.0f };
    float lightColor1[] = { 0.4f, 0.4f, 0.5f, 1.0f };
    glLightfv(GL_LIGHT1, GL_POSITION, lightPos1);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, lightColor1);
    glEnable(GL_LIGHT1);

    // --- DISCO FLOOR (Replaces Green Ground) ---
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, discoTexID);
    setShinyMaterial(WHITE);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f);   glVertex3f(-500, 0, -500);
        glTexCoord2f(10.0f, 0.0f);  glVertex3f(500, 0, -500);
        glTexCoord2f(10.0f, 10.0f); glVertex3f(500, 0, 500);
        glTexCoord2f(0.0f, 10.0f);  glVertex3f(-500, 0, 500);
    glEnd();
    glDisable(GL_TEXTURE_2D);

    // Carousel
    glPushMatrix();
    glTranslatef(0.0f, 0.05f, 0.0f);
    drawCarousel();
    glPopMatrix();

    // Text Overlays
    drawOverlays();

    glutSwapBuffers();
}

void keyboard(unsigned char key, int x, int y) {
    switch(key) {
        case ' ': isRotating = !isRotating;
        break;
        case 'd': case 'D':
            rotationSpeed = -rotationSpeed;
            break;
        case 'w': case 'W': camDist -= 2.0f;
        if(camDist < 20.0f) camDist = 20.0f;
        break;
        case 's': case 'S': camDist += 2.0f;
        if(camDist > 150.0f) camDist = 150.0f;
        break;
        case 27: exit(0); break;
    }
    glutPostRedisplay();
}

static void timer(int) {
    gTime += 0.05f;
    if(isRotating) {
        carouselAngle += rotationSpeed;
        if(carouselAngle > 360.0f) carouselAngle -= 360.0f;
        if(carouselAngle < 0.0f) carouselAngle += 360.0f;
        rideTime += 0.05f;
    }
    glutPostRedisplay(); glutTimerFunc(16, timer, 0);
}

void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
            isDragging = (state == GLUT_DOWN);
    lastMouseX = x; lastMouseY = y;
    }
    }
void motion(int x, int y) {
    if (isDragging) {
            camAngleY -= (x - lastMouseX) * 0.5f;
    camPitch += (y - lastMouseY) * 0.5f;
    if (camPitch > 89.0f) camPitch = 89.0f;
    if (camPitch < -10.0f) camPitch = -10.0f;
    lastMouseX = x;
    lastMouseY = y;
    glutPostRedisplay();
    }
    }
void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (float)w / h, 0.1, 200.0);
    glMatrixMode(GL_MODELVIEW);
    }

static void initGL() {
    // Light Blue Background
    glClearColor(0.95f, 0.9f, 0.85f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_NORMALIZE);
    makeWoodTexture();
    makeBaseTexture();
    makeDiscoTexture(); // Load the new texture
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1000, 800);
    glutCreateWindow("Double-Decker Carousel");
    initGL();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(0, timer, 0);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutMainLoop();
    return 0;
}
