#ifndef BALL_H
#define BALL_H

#include "Vector.h"
#include "Particle.h"

class Ball : public Particle {
private:

public:
  //float x;
  //float y;
  //unsigned int colour;
  //unsigned int radius;

  //std::unique_ptr<Vector> vector;

  Ball() {
  }

  Ball(float x, float y) : Particle(x, y, 4, 65535) {
    //this->x = x;
    //this->y = y;

    //this->colour = 65535;
    //this->radius = 4;

    vector = Vector::Zero();
  }

  /*void move(float deltaTime) {
    x += vector->x * deltaTime;
    y += vector->y * deltaTime;
  }*/

  void draw(GFXcanvas16 *canvas) override {
    canvas->fillCircle(x, y, radius, colour);
  }

  bool isMovingOut() {
    if (x > 120 && vector->x > 0)
      return true;
    else if (x < 120 && vector->x < 0)
      return true;
    else if (y > 120 && vector->y > 0)
      return true;
    else if (y < 120 && vector->y < 0)
      return true;

    return false;
  }

  bool reflectOffEdge() {
    float maxDist = 120.0f - radius;

    if (maxDist <= 0.0f)
      return false;

    float dx = x - 120.0f;
    float dy = y - 120.0f;

    float distSq = dx * dx + dy * dy;

    if (distSq > maxDist * maxDist) {
      float dist = sqrtf(distSq);

      if (dist == 0.0f)
        return false;

      float nx = -dx / dist;
      float ny = -dy / dist;

      x = 120 - nx * maxDist;
      y = 120 - ny * maxDist;

      float dot = vector->x * nx + vector->y * ny;

      if (dot < 0.0f) {
        vector->x -= 2.0f * dot * nx;
        vector->y -= 2.0f * dot * ny;

        return true;
      }
    }

    return false;
  }
};

#endif
