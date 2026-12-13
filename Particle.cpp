#include "enums.h"
#include "Particle.h"
#include "Utils.h"

Particle::Particle() {
}

Particle::Particle(float x, float y) {
  this->x = x;
  this->y = y;
}

Particle::Particle(float x, float y, unsigned int radius, unsigned int colour) {
  this->x = x;
  this->y = y;
  this->radius = radius;
  this->colour = colour;
}

void Particle::setMaxAge(unsigned long maxAge) {
  startTime = currentMillis;
  this->maxAge = maxAge;
}

WAD_RESULT Particle::move(float deltaTime) {
  float dx = vector->x * deltaTime;
  float dy = vector->y * deltaTime;

  x += dx;
  y += dy;

  WAD_RESULT wrapped = wrapAroundDisplay(this, vector->x * deltaTime, vector->y * deltaTime);

  if (maxDistance > 0)
    distance += sqrtf(dx * dx + dy * dy);

  return wrapped;
}

bool Particle::goneTheDistance() {
  if (maxDistance > 0 && distance >= maxDistance)
    return true;

  if (maxAge > 0 && millisSince(startTime) >= maxAge)
    return true;

  return false;
}

//bool Particle::wrapAround(float deltaTime) {
//return wrapAroundDisplay(this, radius, vector->x * deltaTime, vector->y * deltaTime);
/*float r = 120.0f + radius;

    float maxDist = r + radius;

    float dx = x - r;
    float dy = y - r;

    float distSq = hypotf(dx, dy);  // sqrtf(dx * dx + dy * dy);

    if (distSq > maxDist) {
      float vdx = dx + vector->x;
      float vdy = dy + vector->y;

      float vdistSq = hypotf(vdx, vdy);  // sqrtf(vdx * vdx + vdy * vdy);

      if (vdistSq > distSq) {
        float nx = dx / distSq;
        float ny = dy / distSq;

        x -= nx * (2.0f * r);
        y -= ny * (2.0f * r);

        return true;
      }
    }

    return false;*/
//}

void Particle::draw(GFXcanvas16 *canvas) {
  if (radius == 0)
    canvas->drawPixel(x, y, colour);
  else
    canvas->fillCircle(x, y, radius, colour);
}
