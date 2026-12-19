#ifndef ROCK_H
#define ROCK_H

#include "Vector.h"
#include "Point.h"
#include "Particle.h"
#include "Utils.h"

#define ROCK_VERTICES 9

extern int rockScores[];

class Rock : public Particle {
private:
  // A set of points to draw the rock.
  //
  Point points[ROCK_VERTICES];
  Point rotatedPoints[ROCK_VERTICES];

  int pointCount;

public:
  unsigned int size;

  float rotationSpeed;
  float rotation;

  bool beenHit = false;

  Rock() {
  }

  Rock(float x, float y, unsigned int size, unsigned int colour = 65535)
    : Particle(x, y, size, colour) {

    if (size < 1)
      size = 1;
    else if (size > 3)
      size = 3;

    this->size = size;
    this->radius = 5 * size;

    rotationSpeed = (float)random(-150, 150) / 40.0f;
    rotation = 0;

    // Create a randomly shapped rock, by taking a number of points around the circumference
    // of the "rock" and setting the vertexes of some of them at a random distance from the
    // center. But leave some of the vertexes at the circumference so the rock looks the
    // proper size.
    //
    float circle = M_TWOPI / (float)ROCK_VERTICES;

    for (int i = 0; i < ROCK_VERTICES; i++) {
      float angle = circle * i;
      int dist = radius;

      if (i % 3 > 0)
        dist = random(radius / 2, radius + 1);

      points[i].x = dist * cosf(angle);
      points[i].y = dist * sinf(angle);

      rotatedPoints[i].x = points[i].x;
      rotatedPoints[i].y = points[i].y;

      rotatedPoints[i].rotate(rotation);
    }
  }

  int getScore() {
    return rockScores[size - 1];
  }

  WAD_RESULT move(float deltaTime) override {
    // Returns whether the rock is wrapped across the display.
    //
    WAD_RESULT wrapped = Particle::move(deltaTime);

    if (wrapped == WRAPPED || wrapped == WRAPPED_SHORT_CHORD) {
      float adjustAngle;

      // If the rock wrapped on a short chord, then adjust
      // its vector to move inside the display.
      //
      if (wrapped == WRAPPED_SHORT_CHORD) {
        float rx = x - 120;
        float ry = y - 120;
        float c = rx * vector->y - ry * vector->x;

        if (c >= 0)
          adjustAngle = 0.5f;
        else
          adjustAngle = -0.5f;
      }
      else
        adjustAngle = (float)random(-150, 150) / 1000.0f;

      vector->rotate(adjustAngle);
    }

    rotation = restrictAngle(rotation + rotationSpeed * deltaTime);

    for (int i = 0; i < ROCK_VERTICES; i++) {
      rotatedPoints[i].x = points[i].x;
      rotatedPoints[i].y = points[i].y;

      rotatedPoints[i].rotate(rotation);
    }

    return wrapped;
  }

  void draw(GFXcanvas16 *canvas) override {
    Point *fPoint;
    Point *tPoint;

    for (int i = 0; i < ROCK_VERTICES; i++) {
      fPoint = &rotatedPoints[i == 0 ? ROCK_VERTICES - 1 : i - 1];
      tPoint = &rotatedPoints[i];

      canvas->drawLine(x + fPoint->x, y + fPoint->y, x + tPoint->x, y + tPoint->y, colour);
    }
  }

  bool isPointInsideRock(float pointX, float pointY) {
    return isPointInside(rotatedPoints, 8, pointX, pointY, x, y);
  }

  Point *getRotatedPoints() {
    return rotatedPoints;
  }
};

#endif
