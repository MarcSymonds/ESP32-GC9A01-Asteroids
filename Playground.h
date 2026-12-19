#ifndef PLAYGROUND_H
#define PLAYGROUND_H

#include <vector>

#include "Adafruit_GC9A01A.h"

extern const GFXfont *hyperspace6pt;
extern const GFXfont *hyperspace20pt;

#include "Particle.h"
//#include "Ball.h"
#include "Rock.h"
#include "Ship.h"
#include "Saucer.h"
#include "Missile.h"
#include "LeaderBoard.h"

enum PlaygroundStatus {
  PS_IDLE,
  PS_PLAYING,
  PS_GETTING_HI_NAME
};

class Playground {
private:
  const int CENTER_X = 120;
  const int CENTER_Y = 120;

  Adafruit_GC9A01A *_tft;

  LeaderBoard *leaderBoard;

  //std::vector<std::unique_ptr<Ball>> balls;
  std::vector<std::unique_ptr<Rock>> rocks;

  std::vector<std::unique_ptr<Particle>> particles;

  Ship ship;
  Saucer saucer;

  GFXcanvas16 canvas;

  unsigned int level = 0;
  unsigned long score = 0;
  int lives = 3;

  PlaygroundStatus status = PS_IDLE;

  char printBuffer[100];

  int minSpeed;
  int maxSpeed;
  int rockCount;

  void createARock(int x, int y, int size, bool newRock);

  unsigned long saucerTime;
  unsigned long saucerCountdown;
  int saucersSpawnedOnLevel = 0;

public:
  Playground();
  Playground(Adafruit_GC9A01A *tft, LeaderBoard *leaderBoard);

  void begin();

  GFXcanvas16 *getCanvas();

  void resetGame();
  void setStatus(PlaygroundStatus);

  bool buttonPressed = false;
  bool anyButtonPressed();

  void enableButtons();
  void disableButtons();

  int livesLeft();
  bool isHighScore();
  void startRecordingHighScore();
  bool recordHighScore();

  //void createSomeBalls(int count);
  void clearRocks();
  void createSomeRocks(int size);
  void fireMissile();
  void incrementScore(int score);
  int getRockCount();
  //int getBallCount();
  int getMissileCount();
  int getParticleCount();
  void update(float deltaTime);
  bool checkForMissileHittingRock(std::unique_ptr<Missile> &missile);
  void rockWasDestroyed(std::unique_ptr<Rock> &rock);
  void draw(float deltaTime, float fps);

  void increaseLevel();

  void checkForCollisions();

  void createExplosionParticles(float x, float y, int count);

  void resetSaucerSpawnTime();
  /*
void resolveBallCollision(Ball& a, Ball& b) {
    // 1. Vector from ball A to ball B
    double dx = b.pos.x - a.pos.x;
    double dy = b.pos.y - a.pos.y;
    double distSq = dx * dx + dy * dy;
    double minDist = a.radius + b.radius; // 8.0 for two radius-4 balls

    // 2. Check for overlap (and guard against exact same position)
    if (distSq >= minDist * minDist || distSq == 0.0) {
        return;
    }

    double dist = std::sqrt(distSq);

    // 3. Unit collision normal (pointing from A to B)
    double nx = dx / dist;
    double ny = dy / dist;

    // 4. Separate the balls equally so they no longer overlap
    double overlap = 0.5 * (minDist - dist);
    a.pos.x -= nx * overlap;
    a.pos.y -= ny * overlap;
    b.pos.x += nx * overlap;
    b.pos.y += ny * overlap;

    // 5. Relative velocity of B with respect to A
    double rvx = b.vel.x - a.vel.x;
    double rvy = b.vel.y - a.vel.y;

    // Velocity along the collision normal
    double velAlongNormal = rvx * nx + rvy * ny;

    // 6. Only resolve if the balls are moving toward each other
    if (velAlongNormal > 0.0) {
        return;
    }

    // 7. Equal-mass elastic impulse: swap normal velocity components
    a.vel.x += velAlongNormal * nx;
    a.vel.y += velAlongNormal * ny;
    b.vel.x -= velAlongNormal * nx;
    b.vel.y -= velAlongNormal * ny;
}
*/
};

#endif