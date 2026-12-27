// Project Title: Rush Hour Taxi
// Student Name: Zunaira Nauman
// Roll Number: 260201087
// Course: Programming Fundamentals
// Section: A 
// ============================================================
//  util.cpp  –  Drawing Utility Library (Implementation)
//  Department of Computing
//
//  This file implements all the helper functions declared in
//  util.h.  You do NOT need to read or modify this file.
// ============================================================

#include "util.h"


// ============================================================
//  Angle Conversion
// ============================================================

// Convert degrees -> radians  (used internally by trig functions)
float Deg2Rad(float degree) {
    return (degree / 180.0f) * M_PI;
}

// Convert radians -> degrees
float Rad2Deg(float radians) {
    return radians * (180.0f / M_PI);
}


// ============================================================
//  Random Number Helpers
// ============================================================

// Seeds the random number generator with the current time so
// you get different numbers every time the game runs.
void InitRandomizer() {
    srand((unsigned int)time(0));
}

// Returns a random integer in the range [rmin, rmax].
long GetRandInRange(const long& rmin, const long& rmax) {
    long range = rmax - rmin;
    return (rand() % range) + rmin;
}


// ============================================================
//  DrawSquare
//  Draws a filled square using two triangles (OpenGL technique).
// ============================================================
void DrawSquare(int sx, int sy, int size, float color[]) {
    int mx = size, my = size;
    glColor3fv(color);
    glBegin(GL_TRIANGLES);
        glVertex4f(sx,          sy,          0, 1);
        glVertex4f(sx + mx - 1, sy,          0, 1);
        glVertex4f(sx + mx - 1, sy + my - 1, 0, 1);
        glVertex4f(sx,          sy,          0, 1);
        glVertex4f(sx + mx - 1, sy + my - 1, 0, 1);
        glVertex4f(sx,          sy + my - 1, 0, 1);
    glEnd();
}


// ============================================================
//  DrawRectangle
//  Same as DrawSquare but width and height can differ.
// ============================================================
void DrawRectangle(int sx, int sy, int mx, int my, float* color) {
    glColor3fv(color);
    glBegin(GL_TRIANGLES);
        glVertex4f(sx,          sy,          0, 1);
        glVertex4f(sx + mx - 1, sy,          0, 1);
        glVertex4f(sx + mx - 1, sy + my - 1, 0, 1);
        glVertex4f(sx,          sy,          0, 1);
        glVertex4f(sx + mx - 1, sy + my - 1, 0, 1);
        glVertex4f(sx,          sy + my - 1, 0, 1);
    glEnd();
}


// ============================================================
//  DrawTriangle
// ============================================================
void DrawTriangle(int x1, int y1, int x2, int y2, int x3, int y3,
                  float color[]) {
    glColor3fv(color);
    glBegin(GL_TRIANGLES);
        glVertex4i(x1, y1, 0, 1);
        glVertex4i(x2, y2, 0, 1);
        glVertex4i(x3, y3, 0, 1);
    glEnd();
}


// ============================================================
//  DrawCircle
//  Approximates a circle using many thin triangles (fan).
// ============================================================

static const int CIRCLE_SEGMENTS = 722;         // more segments = smoother circle
static GLfloat circleVertices[CIRCLE_SEGMENTS][2];

// Pre-computes the (x, y) offsets for each segment of the circle.
static void InitCircleVertices(float radius) {
    float angleStep = M_PI / 360.0f;
    float angle = 0;
    for (int i = 0; i < CIRCLE_SEGMENTS; ++i) {
        circleVertices[i][0] = radius * cos(angle);
        circleVertices[i][1] = radius * sin(angle);
        angle += angleStep;
    }
}

void DrawCircle(float sx, float sy, float radius, float* color) {
    glColor3fv(color);
    InitCircleVertices(radius);
    glBegin(GL_TRIANGLE_FAN);
        glVertex4f(sx, sy, 0, 1);               // center of the circle
        for (int i = 0; i < CIRCLE_SEGMENTS; ++i)
            glVertex4f(sx + circleVertices[i][0],
                       sy + circleVertices[i][1], 0, 1);
    glEnd();
}


// ============================================================
//  Torus2d
//  Draws a curved arc (partial ring).
// ============================================================
void Torus2d(int x, int y, float angle, float length,
             float radius, float width, unsigned int samples,
             float* color) {
    angle  = Deg2Rad(angle);
    length = Deg2Rad(length);

    if (color)
        glColor3fv(color);

    if (samples < 3)
        samples = 3;

    const float outer = radius + width;

    glBegin(GL_QUAD_STRIP);
    for (unsigned int i = 0; i <= samples; ++i) {
        float a = angle + (i / (float)samples) * length;
        glVertex2f(x + radius * cos(a), y + radius * sin(a));
        glVertex2f(x + outer  * cos(a), y + outer  * sin(a));
    }
    glEnd();
}


// ============================================================
//  DrawLine
// ============================================================
void DrawLine(int x1, int y1, int x2, int y2, int lwidth, float* color) {
    glLineWidth(lwidth);
    if (color)
        glColor3fv(color);
    glBegin(GL_LINES);
        glVertex3f(x1, y1, 0.0f);
        glVertex3f(x2, y2, 0.0f);
    glEnd();
}


// ============================================================
//  DrawString
//  Renders text using a built-in bitmap font.
// ============================================================

// Overload that accepts normalized coordinates (used internally).
void DrawString(int x, int y, int width, int height, const string& str,
                float* color) {
    float fx = (float)x / width  * 2.0f - 1.0f;
    float fy = (float)y / height * 2.0f - 1.0f;
    DrawString(fx, fy, str, color);
}

// Main version: x and y are pixel coordinates.
void DrawString(float x, float y, const string& str, float* color) {
    // Available fonts: GLUT_BITMAP_8_BY_13, GLUT_BITMAP_9_BY_15,
    //   GLUT_BITMAP_TIMES_ROMAN_10, GLUT_BITMAP_TIMES_ROMAN_24,
    //   GLUT_BITMAP_HELVETICA_10, GLUT_BITMAP_HELVETICA_12,
    //   GLUT_BITMAP_HELVETICA_18
    GLvoid* font = GLUT_BITMAP_TIMES_ROMAN_24;

    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);

    if (color)
        glColor3fv(color);

    glRasterPos3f(x, y, 1);

    for (int i = 0; i < (int)str.size(); i++)
        glutBitmapCharacter(font, str[i]);

    glPopMatrix();
}


// ============================================================
//  DrawRoundRect
//  Draws a rectangle with smoothly rounded corners.
// ============================================================
#define ROUNDING_POINT_COUNT 16     // higher = smoother corners

typedef struct { float x; float y; } Vector2f;

void DrawRoundRect(float x, float y, float width, float height,
                   float* color, float radius) {
    y = y + height;

    Vector2f top_left[ROUNDING_POINT_COUNT];
    Vector2f top_right[ROUNDING_POINT_COUNT];
    Vector2f bottom_left[ROUNDING_POINT_COUNT];
    Vector2f bottom_right[ROUNDING_POINT_COUNT];

    if (radius == 0.0f) {
        radius = MIN(width, height) * 0.10f;    // default: 10% of smaller side
    }

    float step  = (2.0f * M_PI) / (ROUNDING_POINT_COUNT * 4);
    float angle = 0.0f;

    Vector2f bl_corner = { x + radius, y - height + radius };

    for (int i = 0; i < ROUNDING_POINT_COUNT; ++i) {
        float xo = cosf(angle);
        float yo = sinf(angle);

        top_left[i].x     = bl_corner.x - xo * radius;
        top_left[i].y     = (height - radius * 2.0f) + bl_corner.y - yo * radius;

        top_right[i].x    = (width - radius * 2.0f) + bl_corner.x + xo * radius;
        top_right[i].y    = (height - radius * 2.0f) + bl_corner.y - yo * radius;

        bottom_right[i].x = (width - radius * 2.0f) + bl_corner.x + xo * radius;
        bottom_right[i].y = bl_corner.y + yo * radius;

        bottom_left[i].x  = bl_corner.x - xo * radius;
        bottom_left[i].y  = bl_corner.y + yo * radius;

        angle -= step;
    }

    // Default color: light blue, semi-transparent
    static GLubyte defaultColor[] = { 156, 207, 255, 128 };

    if (color)
        glColor4fv(color);
    else
        glColor4ubv(defaultColor);

    glBegin(GL_TRIANGLE_STRIP);
        // Top section
        for (int i = ROUNDING_POINT_COUNT - 1; i >= 0; i--) {
            glVertex2f(top_left[i].x,  top_left[i].y);
            glVertex2f(top_right[i].x, top_right[i].y);
        }
        // Degenerate vertices to restart the strip
        glVertex2f(top_right[0].x, top_right[0].y);
        glVertex2f(top_right[0].x, top_right[0].y);
        // Center section
        glVertex2f(top_right[0].x,    top_right[0].y);
        glVertex2f(top_left[0].x,     top_left[0].y);
        glVertex2f(bottom_right[0].x, bottom_right[0].y);
        glVertex2f(bottom_left[0].x,  bottom_left[0].y);
        // Bottom section
        for (int i = 0; i < ROUNDING_POINT_COUNT; i++) {
            glVertex2f(bottom_right[i].x, bottom_right[i].y);
            glVertex2f(bottom_left[i].x,  bottom_left[i].y);
        }
    glEnd();
}


// ============================================================
//  Num2Str  –  Convert integer to string
// ============================================================
string Num2Str(int number) {
    stringstream s;
    s << number;
    return s.str();
}


// ============================================================
//  ReadImage  –  Load an image file into a pixel array
//  Uses the CImg library.  Column-major, RGB byte order.
// ============================================================
void ReadImage(string imgname, vector<unsigned char>& imgArray) {
    using namespace cimg_library;
    CImg<unsigned char> img(imgname.c_str());

    imgArray.resize(img.height() * img.width() * 3, 0);

    unsigned char* rp = img.data();
    unsigned char* gp = img.data() + img.height() * img.width();
    unsigned char* bp = gp        + img.height() * img.width();

    int k = 0;
    for (int col = 0; col < img.width(); ++col) {
        int offset = col;
        for (int row = 0; row < img.height(); ++row, offset += img.width()) {
            imgArray[k++] = rp[offset];
            imgArray[k++] = gp[offset];
            imgArray[k++] = bp[offset];
        }
    }
}
