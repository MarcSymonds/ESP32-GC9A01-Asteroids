#ifndef LEADERBOARD_H
#define LEADERBOARD_H

#include "Adafruit_GC9A01A.h"

#define MAX_LEADER_BOARD 5

struct LeaderBoardEntry {
  char name[4];
  unsigned long score;
};

class LeaderBoard {
private:
  LeaderBoardEntry leaderBoard[MAX_LEADER_BOARD];

public:
  char name[4];
  int nameIdx = 0;

  LeaderBoard();

  void begin();
  void save();

  void enableButtons();
  void disableButtons();

  bool isHighScore(int);
  void saveHighScore(int, char *);

  void draw(GFXcanvas16 *canvas);

  void startGetName();

  bool getName(GFXcanvas16 *canvas);
};

#endif
