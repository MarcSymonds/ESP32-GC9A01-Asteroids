#include <algorithm>

#include "Adafruit_GFX.h"
#include "Adafruit_GC9A01A.h"

#include "Utils.h"
#include "Playground.h"

Playground::Playground()
  : canvas(240, 240) {
}

Playground::Playground(Adafruit_GC9A01A *tft)
  : canvas(240, 240) {
  this->_tft = tft;

  //missiles.reserve(4);

  canvas.fillRect(0, 0, 240, 240, GC9A01A_BLACK);
};

void Playground::begin() {
  ship.begin();
}

GFXcanvas16 *Playground::getCanvas() {
  return &canvas;
}

void Playground::createSomeRocks(int size) {
  rockCount = min(4 + (level / 3), (unsigned int)6);
  minSpeed = 27 + level * 3;
  maxSpeed = 45 + level * 5;

  if (maxSpeed > 90) {
    maxSpeed = 90;
    minSpeed = 45;
  }

  int r = 0;
  while (r < rockCount) {
    int x = random(20, 220);
    int y = random(20, 220);

    float dx = ship.x - x;
    float dy = ship.y - y;

    float d = hypotf(dx, dy);

    // Create rocks that are not too close to the ship.
    //
    if (d > 90) {
      createARock(x, y, size, true);

      ++r;
    }
  }
}

void Playground::createARock(int x, int y, int size, bool newRock = false) {
  int c = random(255, 65535);
  int d = random(0, 3);

  switch (d) {
    case 0:
      c = c | 0b1111110000010000;
      break;

    case 1:
      c = c | 0b1000011111110000;
      break;

    default:
      c = c | 0b1000010000011111;
      break;
  }

  //c = 0xffff;

  std::unique_ptr<Rock> rock = std::make_unique<Rock>(x, y, size, c);

  // Create a random movement vector for the rock.
  //
  float angle = M_TWOPI / 1000.0f * random(0, 1001);

  float vx = cosf(angle);
  float vy = sinf(angle);

  if (newRock) {
    // If this is a new rock, then make sure it won't be moving directly towards
    // the ship when it spawns.
    //
    while (isPointingTowards(x, y, vx, vy, ship.x, ship.y, 0.3f)) {
      angle = restrictAngle(angle + 0.0174533f);

      vx = cosf(angle);
      vy = sinf(angle);
    }
  }

  // Give the rock a random speed.
  //
  int speed = random(minSpeed, maxSpeed);

  vx *= speed;
  vy *= speed;

  rock->vector = std::make_unique<Vector>(vx, vy);

  rocks.push_back(std::move(rock));
}

void Playground::fireMissile() {
  ship.fireMissile();
}

void Playground::incrementScore(int score) {
  this->score += score;
}

int Playground::getRockCount() {
  return rocks.size();
}

/*int Playground::getBallCount() {
  return balls.size();
}*/

int Playground::getMissileCount() {
  return ship.getMissileCount();
}

int Playground::getParticleCount() {
  return particles.size();
}

void Playground::increaseLevel() {
  ++level;
}

void Playground::update(float deltaTime) {
  ship.move(deltaTime);
  ship.moveMissiles(deltaTime);  //, this);

  for (int i = 0; i < rocks.size(); i++) {
    std::unique_ptr<Rock> &rock = rocks[i];

    rock->move(deltaTime);
  }

  for (std::vector<std::unique_ptr<Particle>>::iterator iter = particles.begin(); iter != particles.end();) {
    std::unique_ptr<Particle> &particle = *iter;

    if (particle->goneTheDistance())
      iter = particles.erase(iter);
    else {
      particle->move(deltaTime);

      ++iter;
    }
  }
}

/*!
  * @brief Check for collisions between "things". Missiles -> rocks, rocks -> ship etc.
  *
  * Check to see if "something" has hit "something" else, and perform the necessary
  * actions.
  */
void Playground::checkForCollisions() {
  // Rocks: being hit, or hitting something.
  //
  bool rockHit = false;

  std::vector<std::unique_ptr<Rock>> hitRocks;

  for (std::vector<std::unique_ptr<Rock>>::iterator rockIter = rocks.begin(); rockIter != rocks.end();) {
    std::unique_ptr<Rock> &rock = *rockIter;

    rock->beenHit = false;

    // Any player missiles hit this rock?
    //
    for (std::vector<std::unique_ptr<Missile>>::iterator missileIter = ship.missiles.begin(); !rockHit && missileIter != ship.missiles.end();) {
      std::unique_ptr<Missile> &missile = *missileIter;

      if (!rock->beenHit) {
        unsigned long distance = distanceBetween(missile->x, missile->y, rock->x, rock->y);

        if (distance <= (rock->radius + missile->radius) && rock->isPointInsideRock(missile->x, missile->y)) {
          // User missile hit the rock, so add to the score.
          //
          incrementScore(rock->getScore());

          rock->beenHit = true;

          missileIter = ship.missiles.erase(missileIter);
        }
        else
          ++missileIter;
      }
      else
        ++missileIter;
    }

    // The rock was hit, so keep a record.
    //
    if (rock->beenHit) {
      hitRocks.push_back(std::move(rock));
      rockIter = rocks.erase(rockIter);
    }
    else
      ++rockIter;
  }

  for (std::vector<std::unique_ptr<Rock>>::iterator rockIter = hitRocks.begin(); rockIter != hitRocks.end();) {
    std::unique_ptr<Rock> &rock = *rockIter;

    rockWasDestroyed(rock);

    rockIter = hitRocks.erase(rockIter);
  }
}

void Playground::rockWasDestroyed(std::unique_ptr<Rock> &rock) {
  // The hit rock is delete above.
  //
  if (rock->size > 1) {
    // If the hit rock was not the smallest rock, then create some new rocks, the
    // next size down.
    //
    for (int i = 0; i < 2; i++)
      createARock(rock->x, rock->y, rock->size - 1);
  }

  // Create some particles that move away from the hit rock; like debris.
  //
  for (int i = 0; i < 4; i++) {
    std::unique_ptr<Particle> particle = std::make_unique<Particle>(rock->x, rock->y, 0, 0b1111111111100000);

    particle->maxDistance = random(40, 60);
    particle->setMaxAge(2000);

    float a = M_TWOPI * i + ((float)random(-100, 100) / 150.0f);

    particle->vector = std::make_unique<Vector>(rock->vector->x / 3.0f, rock->vector->y / 3.0f);
    particle->vector->rotate(a);

    particles.push_back(std::move(particle));
  }
}

/*!
  * @brief Draw everything.
  * @param deltaTime The microseconds since the last time through the "loop".
  * @param fps The calculated FPS; just for showing in the display.
  *
  * Everything is drawn in to a "canvas" object first, before finally being
  * sent to the screen.
  */
void Playground::draw(float deltaTime, float fps) {
  canvas.fillRect(0, 0, 240, 240, GC9A01A_BLACK);

  canvas.setTextSize(1);
  canvas.setTextColor(0xff00);

  int16_t tx, ty;
  uint16_t tw, th;

  snprintf(printBuffer, 100, "%ld", score);
  canvas.getTextBounds(printBuffer, 0, 0, &tx, &ty, &tw, &th);
  canvas.setFont(hyperspaceBold);
  canvas.setCursor(120 - (tw / 2), 20);
  canvas.print(printBuffer);

  snprintf(printBuffer, 100, "R:%d, M:%d, P:%d", getRockCount(), getMissileCount(), getParticleCount());

  canvas.getTextBounds(printBuffer, 0, 0, &tx, &ty, &tw, &th);
  canvas.setCursor(120 - (tw / 2), 36);
  canvas.print(printBuffer);

  snprintf(printBuffer, 100, "%f - %0.1f", deltaTime, fps);
  canvas.getTextBounds(printBuffer, 0, 0, &tx, &ty, &tw, &th);
  canvas.setCursor(120 - (tw / 2), 200);
  canvas.print(printBuffer);

  ship.drawLives(&canvas, lives);

  for (int i = 0; i < particles.size(); i++)
    particles[i]->draw(&canvas);

  for (int i = 0; i < rocks.size(); i++)
    rocks[i]->draw(&canvas);

  /*for (int i = 0; i < balls.size(); i++)
    balls[i]->draw(&canvas);*/

  ship.drawMissiles(&canvas);

  ship.draw(&canvas);

  // Send the canvas to the display.
  // This call is the most time intensive part of the whole process.
  //
  _tft->drawRGBBitmap(0, 0, canvas.getBuffer(), canvas.width(), canvas.height());
}
