#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <iostream>
#include <vector>
#include <string>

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
int windowWidth = 800;
int windowHeight = 600;

// --- Camera State ---
float camAngleY = 0.0f;
float camPitch  = 20.0f;
float camDist   = 16.0f;
int   lastMouseX, lastMouseY;
bool  isDragging = false;

// Structure to hold a 3D point
struct Point3D { float x, y, z; };

// ----------------------------
// Helpers
// ----------------------------
void setColor(float r, float g, float b, float a = 1.0f) {
    glColor4f(r, g, b, a);
}

// Helper to draw text on screen
void drawString(float x, float y, void *font, const string& text)
{
    glRasterPos2f(x, y);
    for (char c : text) {
        glutBitmapCharacter(font, c);
    }
}

// ----------------------------
//Heads-Up Display (2D Overlay)
// ----------------------------
void drawHUD() {
    // 1. Switch to 2D Orthographic Projection
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    // Map coordinates directly to pixels (0,0 is top-left)
    gluOrtho2D(0, windowWidth, windowHeight, 0);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    // 2. Disable 3D effects for text drawing
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    // 3. Draw Text (White with faint shadow for readability)
    int startX = 20;
    int startY = 30;
    int lineH = 18;

    // Shadow
    setColor(0.1f, 0.1f, 0.1f, 0.8f);
    drawString(startX+1, startY+1, GLUT_BITMAP_HELVETICA_12, "Controls:");
    drawString(startX+1, startY+1 + lineH, GLUT_BITMAP_HELVETICA_12, "Mouse - Left Click + Drag: Rotate Camera");
    drawString(startX+1, startY+1 + lineH*2, GLUT_BITMAP_HELVETICA_12, "- W / S Keys: Zoom In / Out");
    drawString(startX+1, startY+1 + lineH*3, GLUT_BITMAP_HELVETICA_12, "- Arrow Keys: Camera Angles");

    // Main Text
    setColor(1.0f, 1.0f, 1.0f, 1.0f);
    drawString(startX, startY, GLUT_BITMAP_HELVETICA_12, "Controls:");
    drawString(startX, startY + lineH, GLUT_BITMAP_HELVETICA_12, "Mouse - Left Click + Drag: Rotate Camera");
    drawString(startX, startY + lineH*2, GLUT_BITMAP_HELVETICA_12, "- W / S Keys: Zoom In / Out");
    drawString(startX, startY + lineH*3, GLUT_BITMAP_HELVETICA_12, "- Arrow Keys: Camera Angles");

    // Status Message at bottom
    string status = (gTime < 6.0f) ? "Status: Inflating & Heating Air..." : "Status: airborne, anchored with sand bags.";
    setColor(1.0f, 1.0f, 0.0f);
    drawString(20, windowHeight - 20, GLUT_BITMAP_HELVETICA_18, status);


    // 4. Restore 3D State
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

// ----------------------------
// 3D Drawing Functions
// ----------------------------

void drawGround() {
    glDisable(GL_LIGHTING);
    float floorSize = 40.0f; // Total size
    float tileSize = 2.0f;   // Size of one square
    float groundY = 0.0f;

    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);

    // Loop to create a grid of squares
    for (float x = -floorSize; x < floorSize; x += tileSize) {
        for (float z = -floorSize; z < floorSize; z += tileSize) {

            // Checkboard Logic: Alternating Colors
            // We cast to int to check odd/even
            int xi = (int)x;
            int zi = (int)z;

            if ((xi / (int)tileSize + zi / (int)tileSize) % 2 == 0) {
                setColor(0.35f, 0.75f, 0.35f); // Light Green
            } else {
                setColor(0.25f, 0.65f, 0.25f); // Darker Green
            }

            glVertex3f(x, groundY, z);
            glVertex3f(x + tileSize, groundY, z);
            glVertex3f(x + tileSize, groundY, z + tileSize);
            glVertex3f(x, groundY, z + tileSize);
        }
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

// --------------------------------------------------------
//Fluffy Cloud Cluster
// --------------------------------------------------------
void drawCloud(float x, float y, float z, float scale) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(scale, scale, scale);

    // --- MATERIAL & BLENDING ---
    glDisable(GL_LIGHTING); // Clouds look better as pure white ("unlit")
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // CRITICAL FIX: Turn off Depth Mask
    // This tells OpenGL: "Draw these transparent pixels, but don't block
    // things behind them." This makes the cloud look soft like gas.
    glDepthMask(GL_FALSE);

    // Cloud Color: Pure White with 0.85 transparency
    setColor(1.0f, 1.0f, 1.0f, 0.85f);

    // --- DRAW CLUSTER OF SPHERES ---

    // Main Body
    glPushMatrix();
        glScalef(1.5f, 1.0f, 1.0f); // Stretch slightly horizontally
        glutSolidSphere(1.0f, 12, 12);
    glPopMatrix();

    // Top Puff (The "muffin top")
    glPushMatrix();
        glTranslatef(0.2f, 0.9f, 0.0f);
        glScalef(0.8f, 0.9f, 0.8f);
        glutSolidSphere(1.0f, 12, 12);
    glPopMatrix();

    // Left Puff
    glPushMatrix();
        glTranslatef(-1.2f, 0.1f, 0.0f);
        glScalef(0.7f, 0.7f, 0.7f);
        glutSolidSphere(1.0f, 12, 12);
    glPopMatrix();

    // Right Puff
    glPushMatrix();
        glTranslatef(1.2f, 0.1f, 0.3f);
        glScalef(0.75f, 0.75f, 0.75f);
        glutSolidSphere(1.0f, 12, 12);
    glPopMatrix();

    // Front Puff (Adds 3D volume)
    glPushMatrix();
        glTranslatef(0.4f, -0.2f, 0.6f);
        glScalef(0.6f, 0.6f, 0.6f);
        glutSolidSphere(1.0f, 12, 12);
    glPopMatrix();

    // Restore Settings
    glDepthMask(GL_TRUE); // Turn depth writing back on for the rest of the scene
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glPopMatrix();
}



void drawShadow(float heightScale) {
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    float radius = 2.2f - (heightScale * 0.4f);
    float alpha = 0.5f - (heightScale * 0.15f);
    setColor(0.1f, 0.1f, 0.1f, std::max(0.0f, alpha));
    glBegin(GL_TRIANGLE_FAN);
        glVertex3f(0.0f, 0.01f, 0.0f);
        for (int i = 0; i <= 360; i += 10) {
            float rad = i * (M_PI / 180.0f);
            glVertex3f(cos(rad) * std::max(0.2f, radius), 0.01f, sin(rad) * std::max(0.2f, radius));
        }
    glEnd();
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

// Helper: Draw a single Propane Tank
void drawFuelTank() {
    // Metal Tank Body (Grey/Silver)
    setColor(0.6f, 0.6f, 0.65f);

    glPushMatrix();
        // Main Cylinder
        glPushMatrix();
            glRotatef(-90.0f, 1, 0, 0); // Upright
            GLUquadric* q = gluNewQuadric();
            gluCylinder(q, 0.12f, 0.12f, 0.6f, 16, 2);
            gluDeleteQuadric(q);
        glPopMatrix();

        // Top Dome
        glPushMatrix();
            glTranslatef(0.0f, 0.6f, 0.0f);
            glutSolidSphere(0.12f, 16, 16);
        glPopMatrix();

        // Bottom Dome
        glutSolidSphere(0.12f, 16, 16);
    glPopMatrix();
}


// --------------------------------------------------------
// Detailed Wicker Basket
// --------------------------------------------------------
void drawWickerBasket() {
    // Material for Wicker (dull wood)
    float matSpec[] = { 0.1f, 0.1f, 0.1f, 1.0f };
    glMaterialfv(GL_FRONT, GL_SPECULAR, matSpec);
    float matShiny[] = { 5.0f };
    glMaterialfv(GL_FRONT, GL_SHININESS, matShiny);

    // 1. Solid Inner Liner (Dark Brown)
    setColor(0.45f, 0.30f, 0.15f);
    glPushMatrix();
        glScalef(0.78f, 0.58f, 0.78f); // Slightly smaller than outer wicker
        glutSolidCube(1.0f);
    glPopMatrix();

    // 2. Woven Bands (Lighter Brown)
    setColor(0.7f, 0.55f, 0.35f);
    int bands = 6;
    float bandHeight = 0.6f / bands;

    for(int i=0; i<bands; i++) {
        float yPos = -0.3f + (i * bandHeight) + (bandHeight/2.0f);
        // Alternate weave pattern pushing out X or Z
        float weaveX = (i%2==0) ? 0.82f : 0.8f;
        float weaveZ = (i%2!=0) ? 0.82f : 0.8f;

        glPushMatrix();
            glTranslatef(0.0f, yPos, 0.0f);
            glScalef(weaveX, bandHeight * 0.9f, weaveZ);
            glutSolidCube(1.0f);
        glPopMatrix();
    }

    // 3. Top Rim (Dark)
    setColor(0.4f, 0.25f, 0.1f);
    glPushMatrix();
        glTranslatef(0.0f, 0.3f, 0.0f);
        glScalef(0.85f, 0.1f, 0.85f);
        glutSolidCube(1.0f);
    glPopMatrix();
    // --- NEW: DRAW 4 FUEL TANKS ---
    // Position them in the corners of the basket interior
    float tankOffset = 0.25f;

    for(int x=-1; x<=1; x+=2) {
        for(int z=-1; z<=1; z+=2) {
            glPushMatrix();
                // Move to corner, sitting on the floor of the basket
                glTranslatef(x * tankOffset, -0.3f, z * tankOffset);
                drawFuelTank();
            glPopMatrix();
        }
        }
}


// --------------------------------------------------------
// Burner with Preferred Fire Visuals + Intermittent Spitting
// --------------------------------------------------------
void drawBurnerSystem() { // Removed 'bool isInflating' argument
    // 1. The Metal Burner Unit
    setColor(0.3f, 0.3f, 0.3f);
    float matSpec[] = { 0.8f, 0.8f, 0.8f, 1.0f };
    glMaterialfv(GL_FRONT, GL_SPECULAR, matSpec);
    float matShiny[] = { 80.0f };
    glMaterialfv(GL_FRONT, GL_SHININESS, matShiny);

    glPushMatrix();
        glTranslatef(0.0f, 0.6f, 0.0f);
        glPushMatrix();
            glScalef(0.2f, 0.3f, 0.2f);
            glutSolidCube(1.0f);
        glPopMatrix();

        glTranslatef(0.0f, 0.15f, 0.0f);
        glRotatef(90.0f, 1,0,0);
        glutSolidTorus(0.05f, 0.15f, 8, 16);
    glPopMatrix();

    // 2. The FIRE Effect (Intermittent "Spitting")
    // Logic: Sine wave controls on/off rhythm.
    // If wave > -0.2, fire is ON. Otherwise, it pauses.
    bool isSpitting = (sin(gTime * 8.0f) > -0.2f);

    if (isSpitting) {
        glDisable(GL_LIGHTING);
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        // Additive Blending for glowing effect
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);

        // Generate the preferred visual fire look
        glBegin(GL_LINES);
        for(int i=0; i<30; i++) {
            // Random-ish flicker
            float flicker = sin(gTime * 15.0f + i) * 0.5f + 0.5f; // 0.0 to 1.0

            // Color varies from red to yellow
            setColor(1.0f, 0.5f * flicker, 0.0f, 0.6f);

            // Start point (near burner nozzle)
            float startX = sin(i * 7.33f) * 0.1f;
            float startZ = cos(i * 9.11f) * 0.1f;
            float startY = 0.8f;

            // End point (shooting upwards and outwards)
            float endY = 0.8f + 0.5f * flicker + (i%5)*0.1f;
            float endX = startX * (1.0f + flicker*2.0f);
            float endZ = startZ * (1.0f + flicker*2.0f);

            glVertex3f(startX, startY, startZ);
            glVertex3f(endX, endY, endZ);
        }
        glEnd();

        // Restore standard states
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_LIGHTING);
    }
}

void drawSandbag() {
    setColor(0.7f, 0.65f, 0.5f); // Beige
    glPushMatrix();
        glScalef(0.15f, 0.2f, 0.15f);
        glutSolidCube(1.0f);
        setColor(0.6f, 0.55f, 0.4f);
        glTranslatef(0.0f, 0.5f, 0.0f);
        glScalef(0.8f, 0.3f, 0.8f);
        glutSolidCube(1.0f);
    glPopMatrix();
}

void drawRopes(float mouthHeight) {
    glDisable(GL_LIGHTING);
    glLineWidth(2.0f);
    setColor(0.25f, 0.18f, 0.10f);
    float basketOffset = 0.35f;
    float ringOffset = 0.35f * 0.7071f;
    glBegin(GL_LINES);
    for(int x=-1; x<=1; x+=2) for(int z=-1; z<=1; z+=2) {
        glVertex3f(x*basketOffset, 0.35f, z*basketOffset);
        glVertex3f(x*ringOffset, mouthHeight, z*ringOffset);
    }
    glEnd(); glEnable(GL_LIGHTING);
}

// --------------------------------------------------------
//Perfect Grid Alignment (Lines follow the Waves)
// --------------------------------------------------------
void drawRealBalloonShape(float size) {
    // CONSTANTS
    int stacks = 40;          // Vertical resolution
    int numPanels = 20;       // Total number of vertical stripes (Puffs)
    int stepsPerPanel = 6;    // Resolution WITHIN one puff (Smoothness)
    float maxPhi = 2.8f;      // How far down the balloon goes

    // SHAPE SETTINGS
    float widthStretch = 1.35f;
    float panelDepth = 0.05f; // Depth of the valley between puffs

    // COLORS
    float colors[6][3] = {
        {0.8f, 0.2f, 0.8f}, {0.9f, 0.1f, 0.1f}, {1.0f, 0.6f, 0.0f},
        {1.0f, 0.9f, 0.1f}, {0.1f, 0.5f, 0.9f}, {0.1f, 0.8f, 0.2f}
    };

    // ========================================================
    // PASS 1: DRAW SOLID PANELS (Independent Strips)
    // ========================================================
    glEnable(GL_LIGHTING);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0f, 1.0f);
    glShadeModel(GL_SMOOTH);

    for (int i = 0; i < stacks; ++i) {
        float phi1 = maxPhi * (float)i / stacks;
        float phi2 = maxPhi * (float)(i + 1) / stacks;

        for (int p = 0; p < numPanels; ++p) {
            // Color Logic
            int colorIndex = (i / 4 + p) % 6;
            setColor(colors[colorIndex][0], colors[colorIndex][1], colors[colorIndex][2]);

            glBegin(GL_TRIANGLE_STRIP);
            for (int s = 0; s <= stepsPerPanel; ++s) {
                float tRatio = (float)s / stepsPerPanel;
                float theta = 2.0f * M_PI * (float)(p + tRatio) / numPanels;

                // Puff Math
                float puffAngle = (tRatio * 2.0f * M_PI) - M_PI;
                float lobe = 1.0f + panelDepth * cos(puffAngle);

                for (int k = 0; k < 2; k++) {
                    float phi = (k == 0) ? phi1 : phi2;
                    float y = cos(phi); float r = sin(phi);
                    if (phi < M_PI / 2.0f) r = pow(r, 0.8f);
                    if (phi > M_PI / 2.0f) {
                        y *= 1.8f; float taper = (phi - M_PI/2.0f);
                        r *= (1.0f - 0.45f * (taper * taper));
                    }
                    r *= lobe; // Apply Puff

                    float x = r * cos(theta) * size * widthStretch;
                    float y_final = y * size;
                    float z = r * sin(theta) * size * widthStretch;

                    float len = sqrt(x*x + y_final*y_final + z*z);
                    glNormal3f(x/len, y_final/len, z/len);
                    glVertex3f(x, y_final, z);
                }
            }
            glEnd();
        }
    }
    glDisable(GL_POLYGON_OFFSET_FILL);

    // ========================================================
    // PASS 2: DRAW ALIGNED GRID LINES
    // ========================================================
    glDisable(GL_LIGHTING);
    glLineWidth(2.5f);
    setColor(0.0f, 0.0f, 0.0f,0.5f);
    float lineScale = 1.003f;

    // A. VERTICAL LINES (Seams between Panels)
    // We only draw at the START of each panel (s=0), which is the valley.
    for (int p = 0; p < numPanels; ++p) {
        float theta = 2.0f * M_PI * (float)p / numPanels;

        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= stacks; ++i) {
            float phi = maxPhi * (float)i / stacks;

            float y = cos(phi); float r = sin(phi);
            if (phi < M_PI / 2.0f) r = pow(r, 0.8f);
            if (phi > M_PI / 2.0f) {
                y *= 1.8f; float taper = (phi - M_PI/2.0f);
                r *= (1.0f - 0.45f * (taper * taper));
            }

            // At the seam, the puff is at its minimum (-1)
            float lobe = 1.0f + panelDepth * -1.0f;
            r *= lobe;

            float x = r * cos(theta) * size * widthStretch * lineScale;
            float y_final = y * size * lineScale;
            float z = r * sin(theta) * size * widthStretch * lineScale;
            glVertex3f(x, y_final, z);
        }
        glEnd();
    }

    // B. HORIZONTAL LINES (Every 4th stack)
    // CRITICAL FIX: We must loop through every panel/step to follow the waves
    for (int i = 0; i <= stacks; i += 4) {
        float phi = maxPhi * (float)i / stacks;

        glBegin(GL_LINE_LOOP);
        for (int p = 0; p < numPanels; ++p) {
            for (int s = 0; s < stepsPerPanel; ++s) {
                // Same precise theta calc as the Fill Pass
                float tRatio = (float)s / stepsPerPanel;
                float theta = 2.0f * M_PI * (float)(p + tRatio) / numPanels;

                float y = cos(phi); float r = sin(phi);
                if (phi < M_PI / 2.0f) r = pow(r, 0.8f);
                if (phi > M_PI / 2.0f) {
                    y *= 1.8f; float taper = (phi - M_PI/2.0f);
                    r *= (1.0f - 0.45f * (taper * taper));
                }

                // Same precise Puff calc as the Fill Pass
                float puffAngle = (tRatio * 2.0f * M_PI) - M_PI;
                float lobe = 1.0f + panelDepth * cos(puffAngle);
                r *= lobe;

                float x = r * cos(theta) * size * widthStretch * lineScale;
                float y_final = y * size * lineScale;
                float z = r * sin(theta) * size * widthStretch * lineScale;
                glVertex3f(x, y_final, z);
            }
        }
        glEnd();
    }

    glEnable(GL_LIGHTING);
}


void drawEnvelope(float inflation) {
    float matSpec[]={0.3f,0.3f,0.3f,1.0f};
    float matShiny[]={1.0f+(inflation*40.0f)};
    glMaterialfv(GL_FRONT,GL_SPECULAR,matSpec);
    glMaterialfv(GL_FRONT,GL_SHININESS,matShiny);
    glPushMatrix();
        float scaleY=0.2f+0.8f*inflation;
        float scaleXZ=1.1f-0.1f*inflation;
        glScalef(scaleXZ, scaleY, scaleXZ);
        glTranslatef(0.0f, 2.6f, 0.0f);
        drawRealBalloonShape(1.5f);
        float yEnd=cos(2.8f)*1.8f*1.5f;
        setColor(0.2f,0.2f,0.2f);
        glPushMatrix();
        glTranslatef(0.0f,yEnd,0.0f);
        glRotatef(90.0f,1,0,0);
        glutSolidTorus(0.1f,0.35f,10,30);
        glPopMatrix();
    glPopMatrix();
}

// ----------------------------
// Animation & Logic
// ----------------------------
void getAutomaticAnimation(float t, float &outInflation, float &outHeight) {
    if (t < 6.0f) {
            outHeight = 0.0f;
    outInflation = 0.1f + 0.9f * (t / 6.0f);
     }
    else {
            outInflation = 1.0f;
    float flyTime = t - 6.0f;
        outHeight = std::min(1.8f, flyTime * 0.4f) + sin(t * 1.5f) * 0.15f; }
}

Point3D getBasketHookPos(float time, float liftHeight, float sideSign) {
    float balloonY = 0.5f + liftHeight;
    float swayRad = (sin(time) * 3.0f) * (M_PI / 180.0f);
    float localX = sideSign * 0.45f; float localY = 0.3f;
    return { localX * cos(swayRad) - localY * sin(swayRad), balloonY + localX * sin(swayRad) + localY * cos(swayRad), 0.0f };
}

// ----------------------------
// Display Loop
// ----------------------------
static void display()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Camera
    float radTheta = camAngleY * (M_PI / 180.0f); float radPhi = camPitch * (M_PI / 180.0f);
    gluLookAt(camDist * cos(radPhi) * sin(radTheta), camDist * sin(radPhi), camDist * cos(radPhi) * cos(radTheta),
              0.0, 2.0, 0.0, 0.0, 1.0, 0.0);

    float lightPos[] = { 8.0f, 20.0f, 10.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    drawGround();
    // Cloud 1 (Left, Far)
    drawCloud(-25.0f, 15.0f, -35.0f, 2.5f);

    // Cloud 2 (Right, High)
    drawCloud(20.0f, 18.0f, -25.0f, 3.0f);

    // Cloud 3 (Center, Low, very far back)
    drawCloud(5.0f, 10.0f, -45.0f, 2.0f);

    // Cloud 4 (Front Right, smaller)
    drawCloud(25.0f, 12.0f, -10.0f, 1.2f);

    float currentInflation, liftHeight;
    getAutomaticAnimation(gTime, currentInflation, liftHeight);
    drawShadow(liftHeight);

    // Check if inflating for fire effect
    bool isInflating = (gTime < 6.0f);

    // --- DRAW BALLOON ASSEMBLY ---
    glPushMatrix();
        glTranslatef(0.0f, 0.5f + liftHeight, 0.0f);
        glRotatef(sin(gTime) * 3.0f, 0.0f, 0.0f, 1.0f);

        // 1. NEW Wicker Basket
        drawWickerBasket();

        // 2. NEW Burner + Fire
        drawBurnerSystem();

        float mouthHeight = 1.2f;
        drawRopes(mouthHeight);
        glTranslatef(0.0f, mouthHeight, 0.0f);
        drawEnvelope(currentInflation);
    glPopMatrix();

    // --- DRAW ANCHOR SANDBAGS ---
    float dropTime = 5.0f;
    float bagY, bagOffset;
    if (gTime < dropTime) {
            bagY = 0.5f + liftHeight + 0.3f;
            bagOffset = 0.45f; }
    else {
            float dt = gTime - dropTime;
    bagY = std::max(0.1f, (0.5f+liftHeight+0.3f) - (2.0f*dt*dt));
    bagOffset = std::min(1.5f, 0.45f + dt*0.2f);

    }

    for (int i = -1; i <= 1; i += 2) {
        Point3D hook = getBasketHookPos(gTime, liftHeight, (float)i);
        float bagX = (gTime < dropTime) ? hook.x : (float)i * bagOffset;
        float bY = (gTime < dropTime) ? hook.y : bagY;
        float bagZ = (gTime < dropTime) ? hook.z : 0.0f;

        if (gTime >= dropTime) {
            glDisable(GL_LIGHTING);
            glLineWidth(2.0f);
            setColor(0.4f, 0.3f, 0.2f);
            glBegin(GL_LINES);
            glVertex3f(hook.x, hook.y, hook.z);
            glVertex3f(bagX, bY + 0.2f, bagZ);
            glEnd();
            glEnable(GL_LIGHTING);
        }
        glPushMatrix();
            glTranslatef(bagX, bY, bagZ);
            if (gTime < dropTime) glRotatef(sin(gTime) * 3.0f, 0.0f, 0.0f, 1.0f);
            drawSandbag();
        glPopMatrix();
    }

    // --- NEW: Draw HUD LAST (on top of everything) ---
    drawHUD();

    glutSwapBuffers();
}

static void timer(int) {
    gTime += 0.02f;
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);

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
void keyboard(unsigned char key, int, int) {
    switch(key) {
        case 27:
        exit(0);
        break;

        case 'w':
        camDist = std::max(5.0f, camDist - 0.5f);
        break;

        case 'W':
        camDist = std::max(5.0f, camDist - 0.5f);
        break;


        case 's':
        camDist = std::min(40.0f, camDist + 0.5f);
        break;

        case 'S':
        camDist = std::min(40.0f, camDist + 0.5f);
        break;
        }

    }

void specialKeys(int key, int, int) {
    switch(key) {
        case GLUT_KEY_LEFT: camAngleY += 5.0f;
        break;

        case GLUT_KEY_RIGHT: camAngleY -= 5.0f;
        break;

        case GLUT_KEY_UP: camPitch = std::min(89.0f, camPitch + 5.0f);
        break;

        case GLUT_KEY_DOWN: camPitch = std::max(-10.0f, camPitch - 5.0f);
        break;
        }

    }

void reshape(int w, int h) {
    if (h == 0) h = 1;
    // Update globals for HUD
    windowWidth = w;
    windowHeight = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (float)w / h, 0.1, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

static void initGL() {
    glClearColor(0.53f, 0.81f, 0.92f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    GLfloat lightAmb[]={0.2f,0.2f,0.2f,1.0f};
    GLfloat lightDif[]={1.0f,1.0f,1.0f,1.0f};
    GLfloat lightSpec[]={1.0f,1.0f,1.0f,1.0f};
    glLightfv(GL_LIGHT0,GL_AMBIENT,lightAmb);
    glLightfv(GL_LIGHT0,GL_DIFFUSE,lightDif);
    glLightfv(GL_LIGHT0,GL_SPECULAR,lightSpec);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE); glShadeModel(GL_SMOOTH);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(windowWidth, windowHeight);
    glutCreateWindow("Hot Air Balloon");
    initGL();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutTimerFunc(0, timer, 0);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutMainLoop(); return 0;
}
