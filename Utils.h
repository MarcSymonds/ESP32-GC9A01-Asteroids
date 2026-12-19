#ifndef UTILS_H
#define UTILS_H

#include "Point.h"
#include "Particle.h"
#include "enums.h"

#define SCREEN_RADIUS 120

constexpr unsigned long ulMax = std::numeric_limits<unsigned long>::max();

bool isPointInside(Point *points, int numPoints, float x, float y, float offsetX, float offsetY);
bool isPointInside(Point (*points)[2], int numPoints, float x, float y);

bool isPointingTowards(float originX, float originY, float vectorX, float vectorY, float targetX, float targetY, float tolerance);

bool doObjectsIntersect(int (*obj1Points)[4], int obj1Lines, float obj1X, float obj1Y, int (*obj2Points)[4], int obj2Lines, float obj2X, float obj2Y);
bool doObjectsIntersect(Point *obj1Points, int obj1PointCount, float obj1X, float obj1Y, int (*obj2Points)[4], int obj2Lines, float obj2X, float obj2Y);
bool doObjectsIntersect(Point *obj1Points, int obj1PointCount, float obj1X, float obj1Y, Point (*obj2Points)[2], int obj2PointCount, float obj2X, float obj2Y);

float restrictAngle(float);
float distanceBetween(Point *a, Point *b);
float distanceBetween(float x1, float y1, float x2, float y2);

unsigned long millisSince(unsigned long startTime);

WAD_RESULT wrapAroundDisplay(Particle *particle, float vx, float vy);

void drawThing(GFXcanvas16 *canvas, float x, float y, float rotation, int (*thing)[4], int lines, unsigned int colour, float scale = 1.0f);
void drawThing(GFXcanvas16 *canvas, Point (*thing)[2], int lines, unsigned int colour);
void drawThing(GFXcanvas16 *canvas, Point *thing, int lines, unsigned int colour);


void drawExplodingThing(GFXcanvas16 *canvas, float x, float y, float rotation, int (*thing)[4], float *vectors, int lines, unsigned int colour, float distance);
#endif
