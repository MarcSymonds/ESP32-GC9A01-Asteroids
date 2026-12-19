#include "Utils.h"
#include "Playground.h"
#include "Buttons.h"
#include "Ship.h"

#define MAX_MISSILES 4
#define MISSILE_SPEED 100
#define FIRE_DELAY 120

ButtonState fireButtonState;
ButtonState leftButtonState;
ButtonState rightButtonState;
ButtonState thrustButtonState;

unsigned long lastFireTime = 0;

float shipExplodingSpeed = 0;
float shipExplodingDistance = 0;

// The fire button is single shot. So, press to fire a shot, then wait till not pressed before allowing another shot.
//
void ARDUINO_ISR_ATTR fireButton(void *arg) {
  Ship *ship = static_cast<Ship *>(arg);

  if (ship->status != SS_IN_GAME)
    return;

  ButtonState *state = &fireButtonState;

  bool pressed = digitalRead(state->pin) == HIGH;

  if (state->debouncing == 0) {
    state->debouncing = 1;
    state->readTime = millis();
  }
  else if (millisSince(state->readTime) > 50) {
    state->pressed = pressed;

    if (pressed) {
      if (millisSince(lastFireTime) >= FIRE_DELAY) {
        ship->fireMissile();
        lastFireTime = millis();
      }
    }
  }
}


// These buttons are hold downs; so the action is performed while the button is pressed.
//
void ARDUINO_ISR_ATTR thrustButton(void *arg) {
  Ship *ship = static_cast<Ship *>(arg);

  if (ship->status != SS_IN_GAME) {
    ship->thrusting = false;
    return;
  }

  ButtonState *state = &thrustButtonState;

  ship->thrusting = digitalRead(state->pin) == HIGH;
}

void ARDUINO_ISR_ATTR leftButton(void *arg) {
  Ship *ship = static_cast<Ship *>(arg);

  if (ship->status != SS_IN_GAME) {
    ship->turning = 0;
    return;
  }

  ButtonState *state = &leftButtonState;

  if (digitalRead(state->pin) == HIGH) {
    if (ship->turning == 0)
      ship->turning = -1;
  }
  else if (ship->turning == -1)
    ship->turning = 0;
}

void ARDUINO_ISR_ATTR rightButton(void *arg) {
  Ship *ship = static_cast<Ship *>(arg);

  if (ship->status != SS_IN_GAME) {
    ship->turning = 0;
    return;
  }

  ButtonState *state = &rightButtonState;

  if (digitalRead(state->pin) == HIGH) {
    if (ship->turning == 0)
      ship->turning = 1;
  }
  else if (ship->turning == 1)
    ship->turning = 0;
}

Ship::Ship() {
  reset();
}

Ship::Ship(float x, float y, float rotation) {
  reset();
  this->x = x;
  this->y = y;
  this->rotation = rotation;
}

void Ship::begin() {
}

void Ship::enableButtons() {
  leftButtonState.pin = LEFT_PIN;
  attachInterruptArg(digitalPinToInterrupt(LEFT_PIN), leftButton, this, CHANGE);

  rightButtonState.pin = RIGHT_PIN;
  attachInterruptArg(digitalPinToInterrupt(RIGHT_PIN), rightButton, this, CHANGE);

  thrustButtonState.pin = THRUST_PIN;
  attachInterruptArg(digitalPinToInterrupt(THRUST_PIN), thrustButton, this, CHANGE);

  fireButtonState.pin = FIRE_PIN;
  attachInterruptArg(digitalPinToInterrupt(FIRE_PIN), fireButton, this, CHANGE);
}

void Ship::disableButtons() {
  detachInterrupt(digitalPinToInterrupt(LEFT_PIN));
  detachInterrupt(digitalPinToInterrupt(RIGHT_PIN));
  detachInterrupt(digitalPinToInterrupt(THRUST_PIN));
  detachInterrupt(digitalPinToInterrupt(FIRE_PIN));
}

bool Ship::anyButtonPressed() {
  return digitalRead(LEFT_PIN) == HIGH || digitalRead(RIGHT_PIN) == HIGH || digitalRead(THRUST_PIN) == HIGH || digitalRead(FIRE_PIN) == HIGH;
}

/*void Ship::drawThing(GFXcanvas16 *canvas, float x, float y, float rotation, int (*thing)[4], int lines, unsigned int colour, float scale = 1.0f) {
  Point point;

  for (int l = 0; l < lines; l++) {
    Point::RotateAround(x, y, x + (thing[l][0] * scale), y + (thing[l][1] * scale), rotation, &point);

    float sx = point.x;
    float sy = point.y;

    Point::RotateAround(x, y, x + (thing[l][2] * scale), y + (thing[l][3] * scale), rotation, &point);

    float ex = point.x;
    float ey = point.y;

    canvas->drawLine(sx, sy, ex, ey, colour);
  }
}*/

/*void Ship::drawExplodingThing(GFXcanvas16 *canvas, float x, float y, float rotation, int (*thing)[4], float *vectors, int lines, unsigned int colour, float distance) {
  Point point;

  for (int l = 0; l < lines; l++) {
    float vx = cosf(restrictAngle(rotation + vectors[l])) * distance;
    float vy = sinf(restrictAngle(rotation + vectors[l])) * distance;

    Point::RotateAround(x, y, x + (thing[l][0]), y + (thing[l][1]), rotation, &point);

    float sx = point.x + vx;
    float sy = point.y + vy;

    Point::RotateAround(x, y, x + (thing[l][2]), y + (thing[l][3]), rotation, &point);

    float ex = point.x + vx;
    float ey = point.y + vy;

    canvas->drawLine(sx, sy, ex, ey, colour);
  }
}*/

void Ship::reset() {
  x = 120;
  y = 120;
  rotation = 0;
  turning = 0;
}

void Ship::exploding(float deltaTime) {
  shipExplodingDistance += shipExplodingSpeed * deltaTime;
}

void Ship::update(float deltaTime) {
}


void Ship::move(float deltaTime) {

  if (turning != 0)
    rotation = restrictAngle(rotation + TURN_SPEED * turning);

  // Slow down any movement. This will also restrict the top speed of the ship.
  //
  direction.x -= (direction.x / 20.0f);
  direction.y -= (direction.y / 20.0f);

  if (thrusting) {
    float tx = cosf(rotation) * 10.0f;
    float ty = sinf(rotation) * 10.0f;

    direction.x += tx;
    direction.y += ty;

    flameOn = true;
  }
  else {
    flameOn = false;

    if (abs(direction.x) < 1)
      direction.x = 0;

    if (abs(direction.y) < 1)
      direction.y = 0;
  }

  x += direction.x * deltaTime;
  y += direction.y * deltaTime;

  wrapAround();
}

void Ship::wrapAround() {
  Particle p(x, y);
  p.radius = 4;

  if (wrapAroundDisplay(&p, direction.x, direction.y)) {
    x = p.x;
    y = p.y;
  }
}

bool Ship::canFireMissile() {
  return missiles.size() < MAX_MISSILES;
}

void Ship::fireMissile() {
  if (!canFireMissile())
    return;

  std::unique_ptr<Missile> missile = std::make_unique<Missile>(x, y);

  missile->setMaxAge(1800);
  missile->owner = 0;

  missile->vector = std::make_unique<Vector>(rotation);

  missile->vector->x *= MISSILE_SPEED;
  missile->vector->y *= MISSILE_SPEED;

  missile->vector->x += direction.x / 3;
  missile->vector->y += direction.y / 3;

  missiles.push_back(std::move(missile));
}

void Ship::moveMissiles(float deltaTime) {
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

void Ship::drawMissiles(GFXcanvas16 *canvas) {
  for (int i = 0; i < missiles.size(); i++)
    missiles[i]->draw(canvas);
}

int Ship::getMissileCount() {
  return missiles.size();
}

void Ship::draw(GFXcanvas16 *canvas) {
  if (status == SS_IN_GAME) {
    if (thrusting) {
      if (flameOn) {
        // Randomise the length of the flame for the coolness factor.
        //
        int l = random(-22, -10);

        shipFlame[0][2] = l;
        shipFlame[1][2] = l;

        drawThing(canvas, x, y, rotation, shipFlame, 2, 0b1111101111000000);
      }

      flameOn = !flameOn;
    }

    for (int l = 0; l < 3; l++) {
      Point::RotateAround(x, y, x + (shipPoints[l][0]), y + (shipPoints[l][1]), rotation, &rotatedPoints[l][0]);
      Point::RotateAround(x, y, x + (shipPoints[l][2]), y + (shipPoints[l][3]), rotation, &rotatedPoints[l][1]);
    }

    drawThing(canvas, rotatedPoints, 3, 0xffff);
  }
  else if (status == SS_EXPLODING)
    drawExplodingThing(canvas, x, y, rotation, shipPoints, shipPointsExplodingVectors, 3, 0xffffU, shipExplodingDistance);
}

void Ship::drawLives(GFXcanvas16 *canvas, int lives) {
  float x = 120.0f - (12.0f * lives / 2.0f);

  for (int l = 0; l < lives; l++)
    drawThing(canvas, x + 12 * l, 220, -M_PI_2, shipPoints, 3, 0b0111101111101111, 0.66f);
}

void Ship::blownUp() {
  status = SS_EXPLODING;

  shipExplodingSpeed = random(8, 16);
  shipExplodingDistance = 0;
  shipActionTime = millis();
}

/*!
 * @brief Determine if a rock has hit the ship :(
 */
bool Ship::hitByRock(std::unique_ptr<Rock> &rock) {
  float dx = x - rock->x;
  float dy = y - rock->y;

  float d = hypotf(dx, dy);

  if (d > rock->radius + 5)
    return false;
  else
    return true;
}

void Ship::startPlaying() {
  status = SS_IN_GAME;

  reset();
}

void Ship::stopPlaying() {
  status = SS_DEMO_MODE;
}

void Ship::setButtonIntercept(void (*bi)(int)) {
  buttonIntercept = bi;
}

Point (*Ship::getRotatedPoints())[2] {
  return rotatedPoints;
}
