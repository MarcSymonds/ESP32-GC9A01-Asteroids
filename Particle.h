#ifndef PARTICLE_H
#define PARTICLE_H

#include <Adafruit_GFX.h>
#include "Vector.h"
#include "enums.h"

extern unsigned long currentMillis;

//unsigned long aged(unsigned long, unsigned long);

class Particle {
private:
  unsigned long startTime = 0;
  unsigned long maxAge = 0;

public:
  float x;
  float y;
  unsigned int radius;
  unsigned int colour;

  float distance = 0;
  float maxDistance = 0;

  std::unique_ptr<Vector> vector;

  Particle();
  Particle(float x, float y);
  Particle(float x, float y, unsigned int radius, unsigned int colour);

  void setMaxAge(unsigned long maxAge);
  virtual WAD_RESULT move(float deltaTime);
  bool goneTheDistance();
  //bool wrapAround();
  virtual void draw(GFXcanvas16 *canvas);
};

#endif
