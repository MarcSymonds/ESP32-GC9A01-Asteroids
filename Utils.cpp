#include <Arduino.h>
#include <Math.h>

#include "Utils.h"

int orientation(Point *p, Point *q, Point *r) {
  float value = (q->y - p->y) * (r->x - q->x) - (q->x - p->x) * (r->y - q->y);

  if (value == 0.0f)
    return 0;

  return value > 0 ? 1 : 2;
}

bool onSegment(Point *p, Point *q, Point *r) {
  return q->x <= std::max(p->x, r->x)
         && q->x >= std::min(p->x, r->x)
         && q->y <= std::max(p->y, r->y)
         && q->y > -std::min(p->y, r->y);
}

bool doLinesIntersect(Point *af, Point *at, Point *bf, Point *bt) {
  int o1 = orientation(af, at, bf);
  int o2 = orientation(af, bf, bt);
  int o3 = orientation(bf, bt, af);
  int o4 = orientation(bf, bt, at);

  if (o1 != o2 && o3 != o4)
    return true;

  if (o1 == 0 && onSegment(af, bf, at))
    return true;

  if (o2 == 0 && onSegment(af, bt, at))
    return true;

  if (o3 == 0 && onSegment(bf, af, bt))
    return true;

  if (o4 == 0 && onSegment(bf, at, bt))
    return true;

  return false;
}


bool isPointInside(Point *points, int numPoints, float x, float y, float offsetX = 0, float offsetY = 0) {
  bool inside = false;

  Point *fPoint;
  Point *tPoint;

  for (int i = 0; i < numPoints; i++) {
    fPoint = &points[i == 0 ? numPoints - 1 : i - 1];
    tPoint = &points[i];

    if (((offsetY + fPoint->y) <= y && (offsetY + tPoint->y) > y) || ((offsetY + fPoint->y) > y && (offsetY + tPoint->y) <= y)) {
      float vt = (y - (offsetY + fPoint->y)) / ((offsetY + tPoint->y) - (offsetY + fPoint->y));

      if (x < (offsetX + fPoint->x) + vt * ((offsetX + tPoint->x) - (offsetX + fPoint->x)))
        inside = !inside;
    }
  }

  return inside;
}

bool isPointingTowards(float originX, float originY, float vectorX, float vectorY, float targetX, float targetY, float tolerance = 0.3f) {
  float dx = targetX - originX;
  float dy = targetY - originY;

  float angleToTarget = atan2(dy, dx);
  while (angleToTarget < 0)
    angleToTarget += M_TWOPI;

  float angleOfTravel = atan2(vectorY, vectorX);
  while (angleOfTravel < 0)
    angleOfTravel += M_TWOPI;

  float diff = abs(angleToTarget - angleOfTravel);

  if (diff > M_PI)
    diff = M_PI * 2.0f - diff;

  return diff <= tolerance;
}

/*!
 * @brief Keep an angle within the 0 to 2PI range. This is to 
 * prevent overflow errors.
 *
 * @param angle
 *
 * @return 
 */
float restrictAngle(float angle) {

  while (angle >= M_TWOPI)
    angle -= M_TWOPI;

  while (angle < 0)
    angle += M_TWOPI;

  return angle;
}

float distanceBetween(Point *a, Point *b) {
  return hypotf(a->x - b->x, a->y - b->y);
}

float distanceBetween(float x1, float y1, float x2, float y2) {
  return hypotf(x1 - x2, y1 - y2);
}

unsigned long millisSince(unsigned long startTime) {
  unsigned long time = millis();

  if (time < startTime)
    return ulMax - startTime + time;
  else
    return time - startTime;
}

/*!
  * @brief Wrap a particle from one edge of the display to another.
  *
  * If a particle has moved out the edge of the display, then wrap
  * it back to the other side of the display. This works differently
  * to rectangular screens.
  *
  * This is based on an AI response on how to do this:-
  *
  * The cleanest approach is velocity-aligned chord wrapping: when
  * the object crosses the boundary circle of radius R, shift its
  * position backward along its normalized direction vector v̂ by
  * the exact chord length passing through its current point. This
  * guarantees the object re-enters smoothly on the opposite rim
  * along the exact same line of travel.
  *
  * @param particle
  * @param vx
  * @param vy
  *
  * @return true if the particle was wrapped.
  */

bool wrapAroundDisplay(Particle *particle, float vx, float vy) {
  float speed = hypotf(vx, vy);

  float dirX = vx / speed;
  float dirY = vy / speed;

  float relX = particle->x - SCREEN_RADIUS;
  float relY = particle->y - SCREEN_RADIUS;

  float s = relX * dirX + relY * dirY;
  float h = relX * dirY - relY * dirX;

  //char b[50];

  /*if (abs(h) >= SCREEN_RADIUS) {

    snprintf(b, 50, "H: %1.6f", h);
    Serial.println(b);

    return false;
  }*/

  float halfChord = sqrtf(max(0.0f, SCREEN_RADIUS * SCREEN_RADIUS - h * h));
  float wrapLimit = halfChord + particle->radius * 1.5f;
  float fullSpan = 2.0f * wrapLimit;

  if (s > wrapLimit) {
    //snprintf(b, 50, "S: %1.6f - %1.6f", s, wrapLimit);
    //Serial.println(b);

    particle->x -= dirX * fullSpan;
    particle->y -= dirY * fullSpan;

    s -= fullSpan;

    return true;
  }

  return false;
}
