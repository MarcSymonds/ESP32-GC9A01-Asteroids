#include <Arduino.h>
#include <Math.h>

#include "Point.h"
#include "Particle.h"
#include "Vector.h"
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
  //Serial.printf("LINE [%1.6f, %1.6f].[%1.6f, %1.6f] - [%1.6f, %1.6f].[%1.6f, %1.6f]", af->x, af->y, at->x, at->y, bf->x, bf->y, bt->x, bt->y);
  //Serial.println();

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

bool doObjectsIntersect(int (*obj1Points)[4], int obj1Lines, float obj1X, float obj1Y, int (*obj2Points)[4], int obj2Lines, float obj2X, float obj2Y) {
  Point p1f;
  Point p1t;
  Point p2f;
  Point p2t;

  for (int o1 = 0; o1 < obj1Lines; o1++) {
    p1f.set(obj1X + obj1Points[o1][0], obj1Y + obj1Points[o1][1]);
    p1t.set(obj1X + obj1Points[o1][2], obj1Y + obj1Points[o1][3]);

    for (int o2 = 0; o2 < obj2Lines; o2++) {
      p2f.set(obj2X + obj2Points[o2][0], obj2Y + obj2Points[o2][1]);
      p2t.set(obj2X + obj2Points[o2][2], obj2Y + obj2Points[o2][3]);

      if (doLinesIntersect(&p1f, &p1t, &p2f, &p2t))
        return true;
    }
  }

  return false;
}

bool doObjectsIntersect(Point *obj1Points, int obj1PointCount, float obj1X, float obj1Y, int (*obj2Points)[4], int obj2Lines, float obj2X, float obj2Y) {
  Point p1f;
  Point p1t;
  Point p2f;
  Point p2t;

  Point *pf;

  for (int o1 = 0; o1 < obj1PointCount; o1++) {
    pf = o1 == 0 ? &obj1Points[obj1PointCount - 1] : &obj1Points[o1 - 1];

    p1f.set(pf->x + obj1X, pf->y + obj1Y);
    p1t.set(obj1Points[o1].x + obj1X, obj1Points[o1].y + obj1Y);

    for (int o2 = 0; o2 < obj2Lines; o2++) {
      p2f.set(obj2X + obj2Points[o2][0], obj2Y + obj2Points[o2][1]);
      p2t.set(obj2X + obj2Points[o2][2], obj2Y + obj2Points[o2][3]);

      if (doLinesIntersect(&p1f, &p1t, &p2f, &p2t))
        return true;
    }
  }

  return false;
}

bool doObjectsIntersect(Point *obj1Points, int obj1PointCount, float obj1X, float obj1Y, Point (*obj2Points)[2], int obj2PointCount, float obj2X, float obj2Y) {
  Point p1f;
  Point p1t;
  Point p2f;
  Point p2t;

  Point *pf;

  for (int o1 = 0; o1 < obj1PointCount; o1++) {
    pf = o1 == 0 ? &obj1Points[obj1PointCount - 1] : &obj1Points[o1 - 1];

    p1f.set(pf->x + obj1X, pf->y + obj1Y);
    p1t.set(obj1Points[o1].x + obj1X, obj1Points[o1].y + obj1Y);

    for (int o2 = 0; o2 < obj2PointCount; o2++) {
      p2f.set(obj2X + obj2Points[o2][0].x, obj2Y + obj2Points[o2][0].y);
      p2t.set(obj2X + obj2Points[o2][1].x, obj2Y + obj2Points[o2][1].y);

      if (doLinesIntersect(&p1f, &p1t, &p2f, &p2t))
        return true;
    }
  }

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

bool isPointInside(Point (*points)[2], int numPoints, float x, float y) {
  bool inside = false;

  Point *fPoint;
  Point *tPoint;

  for (int i = 0; i < numPoints; i++) {
    fPoint = &points[i][0];
    tPoint = &points[i][1];

    if ((fPoint->y <= y && tPoint->y > y) || (fPoint->y > y && tPoint->y <= y)) {
      float vt = (y - fPoint->y) / (tPoint->y - fPoint->y);

      if (x < fPoint->x + vt * (tPoint->x - fPoint->x))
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
  * it back to the other side of the display along a chord in the
  * direction of travel. This works differently to rectangular
  * screens.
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
  * @return a flag indicating if the particle was wrapped, with 
  * an option if the chord was short.
  */

WAD_RESULT wrapAroundDisplay(Particle *particle, float vx, float vy) {
  float speed = hypotf(vx, vy);

  float dirX = vx / speed;
  float dirY = vy / speed;

  float relX = particle->x - SCREEN_RADIUS;  // X distance between particle and screen edge.
  float relY = particle->y - SCREEN_RADIUS;  // Y distance between particle and screen edge.

  float s = relX * dirX + relY * dirY;
  float h = relX * dirY - relY * dirX;

  float halfChord = sqrtf(max(0.0f, SCREEN_RADIUS * SCREEN_RADIUS - h * h));
  float wrapLimit = halfChord + particle->radius * 1.5f;
  float fullSpan = 2.0f * wrapLimit;

  float dist = hypotf(relX, relY);

  /*if (dist > 140) {
    Serial.printf("DIST %1.6f, %1.6f - %1.6f [%1.6f, %1.6f]", particle->x, particle->y, dist, s, wrapLimit);
    Serial.println();
  }*/

  if (s > wrapLimit) {
    particle->x -= dirX * fullSpan;
    particle->y -= dirY * fullSpan;

    return wrapLimit <= 50 ? WRAPPED_SHORT_CHORD : WRAPPED;
  }

  return NOT_WRAPPED;
}

void drawThing(GFXcanvas16 *canvas, float x, float y, float rotation, int (*thing)[4], int lines, unsigned int colour, float scale) {
  Point point;

  for (int l = 0; l < lines; l++) {
    Point::RotateAround(x, y, x + (thing[l][0] * scale), y + (thing[l][1] * scale), rotation, &point);

    float sx = point.x;
    float sy = point.y;

    Point::RotateAround(x, y, x + (thing[l][2] * scale), y + (thing[l][3] * scale), rotation, &point);

    float ex = point.x;
    float ey = point.y;

    canvas->drawLine(sx, sy, ex, ey, colour);
  }
}

void drawThing(GFXcanvas16 *canvas, Point (*thing)[2], int lines, unsigned int colour) {
  for (int l = 0; l < lines; l++)
    canvas->drawLine(thing[l][0].x, thing[l][0].y, thing[l][1].x, thing[l][1].y, colour);
}

void drawThing(GFXcanvas16 *canvas, Point *thing, int lines, unsigned int colour) {
  Point *pf;

  for (int p = 0; p < lines; p++) {
    pf = p == 0 ? &thing[lines - 1] : &thing[p - 1];

    canvas->drawLine(pf->x, pf->y, thing[p].x, thing[p].y, colour);
  }
}

void drawExplodingThing(GFXcanvas16 *canvas, float x, float y, float rotation, int (*thing)[4], float *vectors, int lines, unsigned int colour, float distance) {
  Point point;

  for (int l = 0; l < lines; l++) {
    float vx = cosf(restrictAngle(rotation + vectors[l])) * distance;
    float vy = sinf(restrictAngle(rotation + vectors[l])) * distance;

    Point::RotateAround(x, y, x + (thing[l][0]), y + (thing[l][1]), rotation, &point);

    float sx = point.x + vx;
    float sy = point.y + vy;

    Point::RotateAround(x, y, x + (thing[l][2]), y + (thing[l][3]), rotation, &point);

    float ex = point.x + vx;
    float ey = point.y + vy;

    canvas->drawLine(sx, sy, ex, ey, colour);
  }
}
