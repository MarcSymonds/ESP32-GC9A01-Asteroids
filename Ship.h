#ifndef SHIP_H
#define SHIP_H

#define TURN_SPEED 0.18f

#include "Vector.h"
#include "Missile.h"
#include "Buttons.h"

#define SHIP_LEFT_PIN 4
#define SHIP_RIGHT_PIN 5
#define SHIP_THRUST_PIN 6
#define SHIP_FIRE_PIN 7

enum ShipStatus { 
  IN_GAME,
  EXPLODING,
  RESAWNING
};

// Forward declare this class so that Ship knows it exists.
//
//class Playground;

class Ship {
private:
  int shipPoints[3][4]{
    { -6, -5, 6, 0 },
    { -6, 5, 6, 0 },
    { -4, -3, -4, 3 }
  };

  int shipFlame[2][4]{
    { -5, -3, -22, 0 },
    { -5, 3, -22, 0 }
  };

  void drawThing(GFXcanvas16 *canvas, float x, float y, float rotation, int (*thing)[4], int lines, unsigned int colour, float scale);

public:
  float x;
  float y;

  ShipStatus status;

  float rotation = 0;

  int turning = 0;
  bool firing = false;
  bool thrusting = false;
  bool flameOn = false;

  Vector direction;

  std::vector<std::unique_ptr<Missile>> missiles;

  Ship();
  Ship(float x, float y, float rotation);

  void begin();

  void reset();
  void move(float deltaTime);
  void wrapAround();
  bool canFireMissile();
  void fireMissile();
  void moveMissiles(float deltaTime);//, Playground *playground);
  void drawMissiles(GFXcanvas16 *canvas);
  int getMissileCount();
  void draw(GFXcanvas16 *canvas);

  void drawLives(GFXcanvas16 *canvas, int);

  bool hitByRock(std::unique_ptr<Rock> &rock);
  void blownUp();
};

#endif