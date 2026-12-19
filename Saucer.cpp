#include <Adafruit_GFX.h>

#include "Utils.h"
#include "Saucer.h"
#include "Vector.h"

#define MISSILE_SPEED 95

Saucer::Saucer() {
}

void Saucer::spawn(float x, float y, SaucerSize size) {
  this->x = x;
  this->y = y;
  this->size = size;
}

void Saucer::spawn(int sizeRatio) {
  int r = random(0, 101);

  size = sizeRatio > r ? SC_LARGE : SC_SMALL;

  scale = size == SC_SMALL ? 1.1f : 1.9f;

  for (int i = 0; i < 10; i++) {
    for (int j = 0; j < 4; j++)
      scaledPoints[i][j] = saucerPoints[i][j] * scale;
  }

  direction.y = 0;

  y = (float)random(30, 210);

  float vx;
  float vy = y - 120.0f;

  if (random(0, 101) > 50) {
    vx = 120.0f;
    moving = 1;

    direction.x = 1.0f;
  }
  else {
    vx = -120.0f;
    moving = -1;

    direction.x = -1.0f;
  }

  float angleToSpawn = atan2(vy, vx);

  x = 120.0f - cosf(angleToSpawn) * 120.0f;
  y = 120.0f - sinf(angleToSpawn) * 120.0f;

  target.x = x + (random(40, 80)) * moving;

  float dist;

  do {
    target.y = y + random(-50, 50);

    dist = hypotf(target.x - 120, target.y - 120);
  } while (dist > 110);

  distance = hypotf(target.x - x, target.y - y);

  float angle = atan2(target.y - y, target.x - x);

  direction.x = cosf(angle);
  direction.y = sinf(angle);

  speed = random(25, 40);

  status = SC_IN_GAME;

  missileFireTime = millis();
  missileFireCountdown = 1500U;
}

bool Saucer::move(float deltaTime) {
  float nx = x + direction.x * (deltaTime * speed);
  float ny = y + direction.y * (deltaTime * speed);

  float travelled = hypotf(x - nx, y - ny);

  distance -= travelled;

  if (distance <= 0) {
    target.x = x + (random(40, 80)) * moving;
    target.y = y + random(-50, 50);

    distance = hypotf(target.x - x, target.y - y);

    float angle = atan2(target.y - y, target.x - x);

    direction.x = cosf(angle);
    direction.y = sinf(angle);
  }

  x = nx;
  y = ny;

  for (int i = 0; i < 8; i++) {
    rotatedPoints[i].x = x + scaledPoints[i][0];
    rotatedPoints[i].y = y + scaledPoints[i][1];
  }

  // Has the saucer moved out of the playground?
  //
  float oom = hypotf(120 - x, 120 - y);

  if (oom > 125) {
    status = SC_IDLE;
    return true;
  }

  return false;
}

void Saucer::fireMissile(Ship *ship, int level, int saucersSpawned) {
  if (millisSince(missileFireTime) >= missileFireCountdown) {
    std::unique_ptr<Missile> missile = std::make_unique<Missile>(x, y);

    missile->setMaxAge(1300);
    missile->owner = 1;

    float dx = ship->x - x;
    float dy = ship->y - y;

    float missAngle = 0.62831f / (level + saucersSpawned); // PI / 7.

    //float toShip = atan2(dy, dx);
    float angle = atan2(dy, dx) + ((float)random(-missAngle * -10000, missAngle * 10000) / 10000);

    missile->vector = std::make_unique<Vector>(angle);

    missile->vector->x *= MISSILE_SPEED;
    missile->vector->y *= MISSILE_SPEED;

    missile->vector->x += direction.x / 3;
    missile->vector->y += direction.y / 3;

    missiles.push_back(std::move(missile));

    missileFireTime = millis();
    missileFireCountdown = 1500U;
  }
}

void Saucer::moveMissiles(float deltaTime) {
  for (std::vector<std::unique_ptr<Missile>>::iterator iter = missiles.begin(); iter != missiles.end();) {
    std::unique_ptr<Missile> &missile = *iter;

    if (missile->goneTheDistance())
      iter = missiles.erase(iter);
    else {
      missile->move(deltaTime);

      iter++;
    }
  }
}

void Saucer::drawMissiles(GFXcanvas16 *canvas) {
  for (int i = 0; i < missiles.size(); i++)
    missiles[i]->draw(canvas);
}

void Saucer::draw(GFXcanvas16 *canvas) {
  switch (status) {
    case SC_IN_GAME:
      drawThing(canvas, x, y, 0, scaledPoints, 10, 0xffff);
      break;

    default:
      break;
  }
}

int (*Saucer::getScaledPoints())[4] {
  return &scaledPoints[0];
}

Point *Saucer::getRotatedPoints() {
  return rotatedPoints;
}

void Saucer::blownUp() {
  status = SC_EXPLODING;

  actionTime = millis();
}

int Saucer::scoreValue() {
  switch (size) {
    case SC_SMALL:
      return 1000;

    default:
      return 200;
  }
}
