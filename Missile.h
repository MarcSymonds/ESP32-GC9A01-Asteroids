#ifndef MISSLE_H
#define MISSLE_H

#include "Particle.h"

class Missile : public Particle {
private:
public:
  int owner;

  Missile() {
  }

  Missile(float x, float y, unsigned int colour = 65535)
    : Particle(x, y, 1, colour) {
  }
};

#endif
