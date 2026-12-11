#ifndef VECTOR_H
#define VECTOR_H

#include <memory>
#include <Math.h>

class Vector {
public:
  float x;
  float y;

  Vector() {
    x = 0;
    y = 0;
  }

  Vector(float angle) {
    x = cosf(angle);
    y = sinf(angle);
  }

  Vector(float x, float y) {
    this->x = x;
    this->y = y;
  }

  void normalise() {
    float len = length();

    if (len != 0) {
      x /= len;
      y /= len;
    }
  }

  std::unique_ptr<Vector> getNormal() {
    std::unique_ptr p = std::make_unique<Vector>(y, -x);

    return p;
  }

  void add(std::unique_ptr<Vector> &adjust) {
    x = x + adjust->x;
    y = y + adjust->y;
  }

  void subtract(std::unique_ptr<Vector> &adjust) {
    x = x - adjust->x;
    y = y - adjust->y;
  }

  float getAngle() {
    return atan2f(y, x);
  }

  float length() {
    return sqrtf(x * x + y * y);
  }

  void rotate(float rotation) {
    float c = cosf(rotation);
    float s = sinf(rotation);

    float nx = x * c - y * s;
    float ny = x * s + y * c;

    x = nx;
    y = ny;
  }

  static std::unique_ptr<Vector> Zero() {
    return std::make_unique<Vector>(0, 0);
  }

  static std::unique_ptr<Vector> Random() {
    float x;
    float y;

    do {
      x = (float)random(-100, 100);
      y = (float)random(-100, 100);
    } while (x == 0 || y == 0);

    return std::make_unique<Vector>(x, y);
  }

  static std::unique_ptr<Vector> Rotate(std::unique_ptr<Vector> &vector, float rotation) {
    float c = cosf(rotation);
    float s = sinf(rotation);

    float x = vector->x * c - vector->y * s;
    float y = vector->x * s + vector->y * c;

    return std::make_unique<Vector>(x, y);
  }

  static std::unique_ptr<Vector> Add(std::unique_ptr<Vector> &vectorA, std::unique_ptr<Vector> &vectorB) {
    return std::make_unique<Vector>(vectorA->x + vectorB->x, vectorA->y + vectorB->y);
  }

  static std::unique_ptr<Vector> Subtract(std::unique_ptr<Vector> &vectorA, std::unique_ptr<Vector> &vectorB) {
    return std::make_unique<Vector>(vectorA->x - vectorB->x, vectorA->y - vectorB->y);
  }

  static std::unique_ptr<Vector> Scale(std::unique_ptr<Vector> &vector, float scalar) {
    return std::make_unique<Vector>(vector->x * scalar, vector->y * scalar);
  }
};

#endif