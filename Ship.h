#ifndef SHIP_H
#define SHIP_H

#define TURN_SPEED 0.18f

#include "Rock.h"
#include "Vector.h"
#include "Missile.h"
#include "Buttons.h"

enum ShipStatus {
  SS_DEMO_MODE,
  SS_IN_GAME,
  SS_EXPLODING,
  SS_DONE_EXPLODING,
  SS_RESPAWNING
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

  Point rotatedPoints[3][2];

  float shipPointsExplodingVectors[3]{ -M_PI_2, M_PI_2, M_PI };

  int shipFlame[2][4]{
    { -5, -3, -22, 0 },
    { -5, 3, -22, 0 }
  };

  //void drawThing(GFXcanvas16 *canvas, float x, float y, float rotation, int (*thing)[4], int lines, unsigned int colour, float scale);
  //void drawExplodingThing(GFXcanvas16 *canvas, float x, float y, float rotation, int (*thing)[4], float *vectors, int lines, unsigned int colour, float distance);

  void (*buttonIntercept)(int) = NULL;
public:
  float x;
  float y;

  ShipStatus status;

  unsigned long shipActionTime = 0;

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

  void enableButtons();
  void disableButtons();

  void update(float deltaTime);
  void move(float deltaTime);
  void wrapAround();

  bool canFireMissile();
  void fireMissile();
  void moveMissiles(float deltaTime);  //, Playground *playground);
  void drawMissiles(GFXcanvas16 *canvas);
  int getMissileCount();

  void draw(GFXcanvas16 *canvas);

  void drawLives(GFXcanvas16 *canvas, int);

  bool hitByRock(std::unique_ptr<Rock> &rock);
  void blownUp();
  void exploding(float);

  bool anyButtonPressed();

  void startPlaying();
  void stopPlaying();

  void setButtonIntercept(void (*)(int));

  Point (*getRotatedPoints())[2];
};

#endif