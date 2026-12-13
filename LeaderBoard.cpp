#include <Preferences.h>
#include "Adafruit_GFX.h"

#include "Ship.h"
#include "LeaderBoard.h"

const char *Pref_GameData = "game-data";
const char *Pref_LeaderBoard = "leaderBoard";

extern const GFXfont *hyperspace8pt;

Preferences preferences;

char *allowedChars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ.-#?";

unsigned int hsFade = 0;
int hsFadeDir = 1;
unsigned long debounceTime = 0;

int charIndex(char c) {
  for (int i = 0; i < strlen(allowedChars); i++) {
    if (allowedChars[i] == c)
      return i;
  }

  return 0;
}

void ARDUINO_ISR_ATTR nextNameLetter(void *arg) {
  LeaderBoard *leaderBoard = static_cast<LeaderBoard *>(arg);

  if (millisSince(debounceTime) < 150)
    return;

  debounceTime = millis();

  if (leaderBoard->nameIdx >= 0 && leaderBoard->nameIdx < 3) {
    int ac = charIndex(leaderBoard->name[leaderBoard->nameIdx]) + 1;

    if (ac >= strlen(allowedChars))
      ac = 0;

    leaderBoard->name[leaderBoard->nameIdx] = allowedChars[ac];
  }
}

void ARDUINO_ISR_ATTR prevNameLetter(void *arg) {
  LeaderBoard *leaderBoard = static_cast<LeaderBoard *>(arg);

  if (millisSince(debounceTime) < 150)
    return;

  debounceTime = millis();

  if (leaderBoard->nameIdx >= 0 && leaderBoard->nameIdx < 3) {
    int ac = charIndex(leaderBoard->name[leaderBoard->nameIdx]) - 1;

    if (ac < 0)
      ac = strlen(allowedChars) - 1;

    leaderBoard->name[leaderBoard->nameIdx] = allowedChars[ac];
  }
}

void ARDUINO_ISR_ATTR enterNameLetter(void *arg) {
  LeaderBoard *leaderBoard = static_cast<LeaderBoard *>(arg);

  if (millisSince(debounceTime) < 150)
    return;

  debounceTime = millis();

  if (leaderBoard->nameIdx < 3)
    leaderBoard->nameIdx++;
}

LeaderBoard::LeaderBoard() {}

void LeaderBoard::begin() {
  preferences.begin(Pref_GameData, false);

  size_t len = preferences.getBytesLength(Pref_LeaderBoard);

  if (len == sizeof(leaderBoard))
    preferences.getBytes(Pref_LeaderBoard, leaderBoard, sizeof(leaderBoard));
  else {
    for (int i = 0; i < MAX_LEADER_BOARD; i++) {
      strcpy(leaderBoard[i].name, "---");
      leaderBoard[i].score = 0;
    }
  }

  preferences.end();
}

/*!
 * @brief Save the leaderboard to Preferences.
*/
void LeaderBoard::save() {
  preferences.begin(Pref_GameData, false);
  preferences.putBytes(Pref_LeaderBoard, leaderBoard, sizeof(leaderBoard));
  preferences.end();
}

bool LeaderBoard::isHighScore(int score) {
  return score > leaderBoard[MAX_LEADER_BOARD - 1].score;
}

/*!
 * @brief Save the score and name to the leaderboard.
 *
 * @param score
 * @param name
 */
void LeaderBoard::saveHighScore(int score, char *name) {
  for (int j = 0; j < MAX_LEADER_BOARD; j++) {
    if (score > leaderBoard[j].score) {
      for (int k = MAX_LEADER_BOARD - 1; k > j; k--)
        leaderBoard[k] = leaderBoard[k - 1];

      leaderBoard[j].score = score;
      strncpy(leaderBoard[j].name, name, 4);

      break;
    }
  }
}

/*!
 * @brief Draw the leaderboard on to the canvas.
 *
 * @param canvas
 */
void LeaderBoard::draw(GFXcanvas16 *canvas) {
  int16_t tx, ty;
  uint16_t tw, th;

  char b[30];

  /*hsFade += hsFadeDir;

  if (hsFade == 0 || hsFade == 7)
    hsFadeDir = -hsFadeDir;*/

  //unsigned int c = 0xffffU;  // ^ (hsFade | (hsFade << 6) | (hsFade << 11));

  canvas->setTextColor(0xffffU);

  snprintf(b, 30, "High Scores");

  int y = 60;

  canvas->getTextBounds(b, 0, 0, &tx, &ty, &tw, &th);
  canvas->setCursor(120 - (tw / 2), y);
  canvas->print(b);

  y += 25;

  for (int i = 0; i < MAX_LEADER_BOARD; i++, y += 20) {
    snprintf(b, 30, "%s - %6lu", leaderBoard[i].name, leaderBoard[i].score);

    canvas->getTextBounds(b, 0, 0, &tx, &ty, &tw, &th);
    canvas->setCursor(120 - (tw / 2), y);
    canvas->print(b);
  }
}

/*!
 * @brief Set up buttons to use during entering name for the leaderboard.
 */
void LeaderBoard::enableButtons() {
  attachInterruptArg(digitalPinToInterrupt(LEFT_PIN), prevNameLetter, this, RISING);
  attachInterruptArg(digitalPinToInterrupt(RIGHT_PIN), nextNameLetter, this, RISING);
  attachInterruptArg(digitalPinToInterrupt(FIRE_PIN), enterNameLetter, this, RISING);
}

/*!
 * @brief Detach the buttons.
 */
void LeaderBoard::disableButtons() {
  detachInterrupt(digitalPinToInterrupt(LEFT_PIN));
  detachInterrupt(digitalPinToInterrupt(RIGHT_PIN));
  detachInterrupt(digitalPinToInterrupt(FIRE_PIN));
}

/*!
 * @brief Start the process for the user to enter their name for the leaderboard.
 */
void LeaderBoard::startGetName() {
  nameIdx = 0;
  hsFade = 0;
  hsFadeDir = 1;
  strcpy(name, "AAA");

  enableButtons();
}

/*!
 * @brief Draw the fields for the user to enter their name for the leaderboard.
 * The actual selecting of the letters is performed in the button interrupts
 * above.
 *
 * @param canvas
 */
bool LeaderBoard::getName(GFXcanvas16 *canvas) {
  int16_t tx, ty;
  uint16_t tw, th;

  char b[30];

  hsFade += hsFadeDir;

  if (hsFade == 0 || hsFade == 7)
    hsFadeDir = -hsFadeDir;

  unsigned int c = 0xffffU ^ (hsFade | (hsFade << 6) | (hsFade << 11));

  canvas->setTextColor(0xffff);
  canvas->setFont(hyperspace8pt);
  canvas->setTextSize(1);

  snprintf(b, 30, "High Score");
  canvas->getTextBounds(b, 0, 0, &tx, &ty, &tw, &th);
  canvas->setCursor(120 - (tw / 2), 80);
  canvas->print(b);

  canvas->setTextSize(2);

  canvas->getTextBounds(name, 0, 0, &tx, &ty, &tw, &th);

  int x = 120 - (tw / 2);
  canvas->setCursor(x, 120);

  for (int idx = 0; idx < 3; idx++) {
    canvas->setTextColor(idx == nameIdx ? c : 0xffffU);

    canvas->print(name[idx]);
  }

  return nameIdx >= 3;
}
