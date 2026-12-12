#ifndef UTILS_H
#define UTILS_H

#include "Point.h"
#include "Particle.h"
#include "enums.h"

#define SCREEN_RADIUS 120

constexpr unsigned long ulMax = std::numeric_limits<unsigned long>::max();

bool isPointInside(Point *points, int numPoints, float x, float y, float offsetX, float offsetY);
bool isPointingTowards(float originX, float originY, float vectorX, float vectorY, float targetX, float targetY, float tolerance);

float restrictAngle(float);
float distanceBetween(Point *a, Point *b);
float distanceBetween(float x1, float y1, float x2, float y2);

unsigned long millisSince(unsigned long startTime);

WAD_RESULT wrapAroundDisplay(Particle *particle, float vx, float vy);

#endif
