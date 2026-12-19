#ifndef SAUCER_H
#define SAUCER_H

#include "Ship.h"
#include "Vector.h"
#include "Missile.h"
#include "Point.h"

enum SaucerStatus {
  SC_IDLE,
  SC_IN_GAME,
  SC_EXPLODING,
  SC_DONE_EXPLODING
};

enum SaucerSize {
  SC_LARGE,
  SC_SMALL
};

class Saucer {
private:
  SaucerSize size;
  float scale;

  int saucerPoints[10][4] = {
    // These first 8 lines define the outline of the saucer.
    // These can be used to determine a hit by checking for
    // a point inside this outline.
    //
    { -1, -3, 1, -3 },
    { 1, -3, 2, -1 },
    { 2, -1, 5, 1 },
    { 5, 1, 2, 3 },
    { 2, 3, -2, 3 },
    {
      -2,
      3,
      -5,
      1,
    },
    {
      -5,
      1,
      -2,
      -1,
    },
    { -2, -1, -1, -3 },

    // These 2 lines are horizontal lines across the saucer.
    //
    { -2, -1, 2, -1 },
    { -5, 1, 5, 1 }
  };

  unsigned long missileFireTime;
  unsigned long missileFireCountdown;

  int scaledPoints[10][4];

  Point rotatedPoints[8];

public:
  float x;
  float y;
  float radius;

  SaucerStatus status = SC_IDLE;

  Vector direction;
  Point target;

  int moving;
  float distance;
  unsigned int speed;

  unsigned long actionTime;

  std::vector<std::unique_ptr<Missile>> missiles;

  Saucer();

  void spawn(int sizeRatio);
  void spawn(float x, float y, SaucerSize size);

  bool move(float deltaTime);
  void fireMissile(Ship *, int level, int saucersSpawned);
  void moveMissiles(float deltaTime);
  void drawMissiles(GFXcanvas16 *canvas);
  void draw(GFXcanvas16 *canvas);

  int (*getScaledPoints())[4];
  Point *getRotatedPoints();

  void blownUp();
  int scoreValue();
};

#endif
