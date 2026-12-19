#ifndef POINT_H
#define POINT_H

#include <Math.h>

class Point {
public:
  float x;
  float y;

  Point() {
  }

  Point(float x, float y) {
    this->x = x;
    this->y = y;
  }

  void set(float x, float y) {
    this->x = x;
    this->y = y;
  }

  void rotate(float angle) {
    float nx = x * cosf(angle) - y * sinf(angle);
    float ny = x * sinf(angle) + y * cosf(angle);

    x = nx;
    y = ny;
  }

  void rotate(float angle, Point *rotatedPoint) {
    rotatedPoint->x = x * cosf(angle) - y * sinf(angle);
    rotatedPoint->y = x * sinf(angle) + y * cosf(angle);
  }

  void move(float angle, float distance) {
    float nx = x * cosf(angle) - y * sinf(angle);
    float ny = x * sinf(angle) + y * cosf(angle);

    x = nx;
    y = ny;
  }

  static void RotateAround(float centerX, float centerY, float pointX, float pointY, float angle, Point *rotatedPoint) {
    float dx = pointX - centerX;
    float dy = pointY - centerY;

    float c = cosf(angle);
    float s = sinf(angle);

    rotatedPoint->x = centerX + dx * c - dy * s;
    rotatedPoint->y = centerY + dx * s + dy * c;
  }
};

#endif
