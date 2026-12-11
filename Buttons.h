#ifndef BUTTONS_H
#define BUTTONS_H

const int LEFT_PIN = 4;
const int RIGHT_PIN = 5;
const int THRUST_PIN = 6;
const int FIRE_PIN = 7;

struct ButtonState {
  int pin;
  unsigned long readTime = 0;
  int debouncing = 0;
  bool pressed = false;
};

#endif
