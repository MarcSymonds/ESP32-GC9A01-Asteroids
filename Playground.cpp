#include <algorithm>
#include <Math.h>

#include "Adafruit_GFX.h"
#include "Adafruit_GC9A01A.h"

#include "Saucer.h"
#include "Buttons.h"
#include "Utils.h"
#include "Playground.h"

//#define SHOW_STATS

//unsigned long pg_shipActionTime;

void ARDUINO_ISR_ATTR playgroundButtonPressed(void *arg) {
  Playground *playground = static_cast<Playground *>(arg);

  playground->buttonPressed = digitalRead(LEFT_PIN) == HIGH || digitalRead(RIGHT_PIN) == HIGH || digitalRead(THRUST_PIN) == HIGH || digitalRead(FIRE_PIN) == HIGH;
}

Playground::Playground()
  : canvas(240, 240) {
}

Playground::Playground(Adafruit_GC9A01A *tft, LeaderBoard *leaderBoard)
  : canvas(240, 240) {
  this->_tft = tft;
  this->leaderBoard = leaderBoard;

  canvas.fillRect(0, 0, 240, 240, GC9A01A_BLACK);
};

void Playground::begin() {
  ship.begin();
  status = PS_IDLE;
}

void Playground::resetGame() {
  lives = 3;
  score = 0;
  level = 1;

  resetSaucerSpawnTime();
}

void Playground::enableButtons() {
  buttonPressed = false;

  attachInterruptArg(digitalPinToInterrupt(LEFT_PIN), playgroundButtonPressed, this, CHANGE);
  attachInterruptArg(digitalPinToInterrupt(RIGHT_PIN), playgroundButtonPressed, this, CHANGE);
  attachInterruptArg(digitalPinToInterrupt(THRUST_PIN), playgroundButtonPressed, this, CHANGE);
  attachInterruptArg(digitalPinToInterrupt(FIRE_PIN), playgroundButtonPressed, this, CHANGE);
}

void Playground::disableButtons() {
  detachInterrupt(digitalPinToInterrupt(LEFT_PIN));
  detachInterrupt(digitalPinToInterrupt(RIGHT_PIN));
  detachInterrupt(digitalPinToInterrupt(THRUST_PIN));
  detachInterrupt(digitalPinToInterrupt(FIRE_PIN));
}

void Playground::setStatus(PlaygroundStatus newStatus) {
  status = newStatus;

  if (status == PS_PLAYING) {
    ship.enableButtons();
    ship.startPlaying();
  }
  else if (status == PS_GETTING_HI_NAME) {
    leaderBoard->startGetName();
  }
}

bool Playground::anyButtonPressed() {
  return buttonPressed;
}

GFXcanvas16 *Playground::getCanvas() {
  return &canvas;
}

void Playground::clearRocks() {
  rocks.clear();
}

int Playground::livesLeft() {
  return lives;
}

bool Playground::isHighScore() {
  return leaderBoard->isHighScore(score);
}

void Playground::startRecordingHighScore() {
  leaderBoard->startGetName();
}

bool Playground::recordHighScore() {
  if (leaderBoard->getName(&canvas)) {
    leaderBoard->disableButtons();

    leaderBoard->saveHighScore(score, leaderBoard->name);
    leaderBoard->save();
    return true;
  }
  else
    return false;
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
    int x = random(-20, 220);
    int y = random(-20, 220);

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
  saucersSpawnedOnLevel = 0;
  resetSaucerSpawnTime();
  ++level;
}

void Playground::update(float deltaTime) {
  if (status == PS_PLAYING) {
    bool canSpawn = true;

    switch (ship.status) {
      case SS_EXPLODING:
        if (millisSince(ship.shipActionTime) > 3000) {
          ship.status = SS_DONE_EXPLODING;

          ship.shipActionTime = millis();
        }
        else
          ship.exploding(deltaTime);
        break;

      case SS_DONE_EXPLODING:
        if (millisSince(ship.shipActionTime) > 4000) {
          ship.reset();

          if (--lives == 0) {
            ship.disableButtons();

            ship.status = SS_DEMO_MODE;
          }
          else {
            ship.status = SS_RESPAWNING;

            ship.shipActionTime = millis();
          }
        }
        break;

      case SS_RESPAWNING:
        canSpawn = true;

        if (saucer.status == SC_IDLE) {
          for (int i = 0; i < rocks.size() && canSpawn; i++) {
            std::unique_ptr<Rock> &rock = rocks[i];

            unsigned long distance = distanceBetween(ship.x, ship.y, rock->x, rock->y);

            if (distance < 30)
              canSpawn = false;
            else if (isPointingTowards(rock->x, rock->y, rock->vector->x, rock->vector->y, ship.x, ship.y, 0.3f))
              canSpawn = false;
          }

          if (canSpawn) {
            ship.status = SS_IN_GAME;

            resetSaucerSpawnTime();
          }
        }
        break;

      default:
        //
        break;
    }

    ship.move(deltaTime);

    if (ship.status == SS_IN_GAME && saucer.status == SC_IDLE && millisSince(saucerTime) > saucerCountdown) {
      // Calculate a ration of spawning a small or large saucer.
      //
      int ratio = saucersSpawnedOnLevel > 5 ? 10 : std::max(30U, 110 - level * 5);

      saucer.spawn(ratio);

      ++saucersSpawnedOnLevel;
    }
  }

  switch (saucer.status) {
    case SC_IN_GAME:
      if (saucer.move(deltaTime)) {
        // saucer moved out of playground.
        //
        resetSaucerSpawnTime();
      }
      else if (ship.status == SS_IN_GAME)
        saucer.fireMissile(&ship, level, saucersSpawnedOnLevel);
      break;

    case SC_EXPLODING:
      if (millisSince(saucer.actionTime) > 4000) {
        saucer.status = SC_IDLE;
        resetSaucerSpawnTime();
      }
      break;

    default:
      break;
  }

  ship.moveMissiles(deltaTime);
  saucer.moveMissiles(deltaTime);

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
  //bool rockHit = false;

  unsigned long distance;

  std::vector<std::unique_ptr<Rock>> hitRocks;

  for (std::vector<std::unique_ptr<Rock>>::iterator rockIter = rocks.begin(); rockIter != rocks.end();) {
    std::unique_ptr<Rock> &rock = *rockIter;

    rock->beenHit = false;

    // Any player missiles hit this rock? :)
    //
    for (std::vector<std::unique_ptr<Missile>>::iterator missileIter = ship.missiles.begin(); missileIter != ship.missiles.end() && !rock->beenHit;) {
      std::unique_ptr<Missile> &missile = *missileIter;

      if (!rock->beenHit) {
        distance = distanceBetween(missile->x, missile->y, rock->x, rock->y);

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

    // Any saucer missiles hit this rock?
    //
    for (std::vector<std::unique_ptr<Missile>>::iterator missileIter = saucer.missiles.begin(); missileIter != saucer.missiles.end();) {
      std::unique_ptr<Missile> &missile = *missileIter;

      if (!rock->beenHit) {
        distance = distanceBetween(missile->x, missile->y, rock->x, rock->y);

        if (distance <= (rock->radius + missile->radius) && rock->isPointInsideRock(missile->x, missile->y)) {
          rock->beenHit = true;

          missileIter = saucer.missiles.erase(missileIter);
        }
        else
          ++missileIter;
      }
      else
        ++missileIter;
    }

    if (!rock->beenHit && saucer.status == SC_IN_GAME) {
      // Did the rock hit the saucer? :)
      //
      distance = distanceBetween(saucer.x, saucer.y, rock->x, rock->y);

      if (distance < rock->radius + 7) {
        if (doObjectsIntersect(rock->getRotatedPoints(), ROCK_VERTICES, rock->x, rock->y, saucer.getScaledPoints(), 8, saucer.x, saucer.y)) {
          saucer.blownUp();
          createExplosionParticles(saucer.x, saucer.y, 14);

          rock->beenHit = true;
        }
      }
    }

    if (!rock->beenHit && ship.status == SS_IN_GAME) {
      // Did the rock hit the player? :(
      //
      distance = distanceBetween(ship.x, ship.y, rock->x, rock->y);

      if (distance <= rock->radius + 6) {
        ship.blownUp();
        createExplosionParticles(ship.x, ship.y, 20);

        rock->beenHit = true;
      }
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

  if (ship.status == SS_IN_GAME) {
    // Did any of the saucer missiles hit the player?
    //
    for (std::vector<std::unique_ptr<Missile>>::iterator missileIter = saucer.missiles.begin(); missileIter != saucer.missiles.end();) {
      std::unique_ptr<Missile> &missile = *missileIter;

      distance = distanceBetween(missile->x, missile->y, ship.x, ship.y);

      if (distance <= 12) {
        if (isPointInside(ship.getRotatedPoints(), 3, missile->x, missile->y)) {
          ship.blownUp();
          createExplosionParticles(ship.x, ship.y, 20);

          missileIter = saucer.missiles.erase(missileIter);
        }
        else
          ++missileIter;
      }
      else
        ++missileIter;
    }
  }

  if (saucer.status == SC_IN_GAME) {
    // Did any of the user missiles hit the saucer?
    //
    for (std::vector<std::unique_ptr<Missile>>::iterator missileIter = ship.missiles.begin(); missileIter != ship.missiles.end();) {
      std::unique_ptr<Missile> &missile = *missileIter;

      distance = distanceBetween(missile->x, missile->y, saucer.x, saucer.y);

      if (distance < 12 && isPointInside(saucer.getRotatedPoints(), 8, missile->x, missile->y, 0, 0)) {
        incrementScore(saucer.scoreValue());

        saucer.blownUp();
        createExplosionParticles(saucer.x, saucer.y, 14);

        missileIter = ship.missiles.erase(missileIter);
      }
      else
        ++missileIter;
    }
  }

  if (saucer.status == SC_IN_GAME && ship.status == SS_IN_GAME) {
    distance = distanceBetween(ship.x, ship.y, saucer.x, saucer.y);

    if (distance < 12) {
      if (doObjectsIntersect(saucer.getRotatedPoints(), 8, 0, 0, ship.getRotatedPoints(), 3, 0, 0)) {
        saucer.blownUp();
        createExplosionParticles(saucer.x, saucer.y, 14);

        ship.blownUp();
        createExplosionParticles(ship.x, ship.y, 20);
      }
    }
  }

  // Go through any hit rocks, and destroy them.
  //
  for (std::vector<std::unique_ptr<Rock>>::iterator rockIter = hitRocks.begin(); rockIter != hitRocks.end();) {
    std::unique_ptr<Rock> &rock = *rockIter;

    rockWasDestroyed(rock);

    rockIter = hitRocks.erase(rockIter);
  }
}

void Playground::rockWasDestroyed(std::unique_ptr<Rock> &rock) {
  // The hit rock is deleted above.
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
    particle->setMaxAge(random(1750, 2250));

    float a = M_PI_2 * i + ((float)random(-100, 100) / 150.0f);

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
  int16_t tx, ty;
  uint16_t tw, th;

  canvas.fillRect(0, 0, 240, 240, GC9A01A_BLACK);

  canvas.setFont(hyperspace6pt);
  canvas.setTextSize(1);

  //if (status == PS_PLAYING) {
  canvas.setTextColor(0xffff);

  snprintf(printBuffer, 100, "%ld", score);

  canvas.getTextBounds(printBuffer, 0, 0, &tx, &ty, &tw, &th);
  canvas.setCursor(120 - (tw / 2), 20);
  canvas.print(printBuffer);
  //}

#ifdef SHOW_STATS
  canvas.setTextColor(0xff00);

  snprintf(printBuffer, 100, "R:%d, M:%d, P:%d", getRockCount(), getMissileCount(), getParticleCount());

  canvas.getTextBounds(printBuffer, 0, 0, &tx, &ty, &tw, &th);
  canvas.setCursor(120 - (tw / 2), 36);
  canvas.print(printBuffer);

  snprintf(printBuffer, 100, "%f - %0.1f", deltaTime, fps);
  canvas.getTextBounds(printBuffer, 0, 0, &tx, &ty, &tw, &th);
  canvas.setCursor(120 - (tw / 2), 200);
  canvas.print(printBuffer);
#endif

  if (status == PS_PLAYING)
    ship.drawLives(&canvas, lives);

  for (int i = 0; i < particles.size(); i++)
    particles[i]->draw(&canvas);

  for (int i = 0; i < rocks.size(); i++)
    rocks[i]->draw(&canvas);

  /*for (int i = 0; i < balls.size(); i++)
    balls[i]->draw(&canvas);*/

  ship.drawMissiles(&canvas);

  saucer.drawMissiles(&canvas);
  saucer.draw(&canvas);

  if (status == PS_PLAYING)
    ship.draw(&canvas);
  else if (status == PS_GETTING_HI_NAME)
    leaderBoard->getName(&canvas);
  else if (status == PS_IDLE)
    leaderBoard->draw(&canvas);

  // Send the canvas to the display.
  // This call is the most time intensive part of the whole process.
  //
  _tft->drawRGBBitmap(0, 0, canvas.getBuffer(), canvas.width(), canvas.height());
}

void Playground::createExplosionParticles(float x, float y, int count) {
  for (int i = 0; i < count; i++) {
    std::unique_ptr<Particle> particle = std::make_unique<Particle>(x, y, 0, 0b1111111110011000);

    particle->maxDistance = random(40, 80);
    particle->setMaxAge(random(1750, 3000));

    float a = (M_TWOPI / 20.0f) * i + ((float)random(-100, 100) / 150.0f);
    int speed = random(15, 46);

    particle->vector = std::make_unique<Vector>(x / speed, y / speed);
    particle->vector->rotate(a);

    particles.push_back(std::move(particle));
  }
}

void Playground::resetSaucerSpawnTime() {
  saucerTime = millis();
  saucerCountdown = std::max(12000UL, 50000UL - random(0, level) * 500UL);
}
