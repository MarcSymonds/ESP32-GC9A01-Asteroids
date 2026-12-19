#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>

//#define USE_AUDIO

#ifdef USE_AUDIO
#include "FS.h"
#include <LittleFS.h>

#include "Audio.h"
#endif

#include "Buttons.h"
#include "Utils.h"
#include "LeaderBoard.h"
#include "Playground.h"
#include "Hyperspace6ptBitmaps.h"
#include "Hyperspace8ptBitmaps.h"

unsigned long currentMicros;
unsigned long lastMicros;
float deltaTime;

unsigned long currentMillis = 0;
unsigned long lastMillis = 0;

#define TFT_DC 9
#define TFT_CS 10

#define I2S_DOUT 18
#define I2S_BCLK 17
#define I2S_LRC 16

Adafruit_GC9A01A tft(TFT_CS, TFT_DC);

LeaderBoard leaderBoard;
Playground playground(&tft, &leaderBoard);

bool boardCleared = false;
unsigned long delayTime;
int boardsCompleted = 0;

const GFXfont *hyperspace6pt = &Hyperspace6pt;
const GFXfont *hyperspace8pt = &Hyperspace8pt;

enum GameStatus {
  DEMO_MODE,
  START_PLAYING,
  PLAYING,
  RECORDING_HIGH_SCORE,
  BOARD_CLEAR_WAITING_FOR_OBJECTS,
  BOARD_CLEAR_DELAY
};

enum GameStatus gameStatus = DEMO_MODE;

#ifdef USE_AUDIO
Audio audio;

void my_audio_info(Audio::msg_t m) {
  /*switch (m.e) {
    case Audio::evt_info: Serial.printf("info: ....... %s\n", m.msg); break;
    case Audio::evt_eof: Serial.printf("end of file:  %s\n", m.msg); break;
    case Audio::evt_bitrate: Serial.printf("bitrate: .... %s\n", m.msg); break;  // icy-bitrate or bitrate from metadata
    case Audio::evt_icyurl: Serial.printf("icy URL: .... %s\n", m.msg); break;
    case Audio::evt_id3data: Serial.printf("ID3 data: ... %s\n", m.msg); break;  // id3-data or metadata
    case Audio::evt_lasthost: Serial.printf("last URL: ... %s\n", m.msg); break;
    case Audio::evt_name: Serial.printf("station name: %s\n", m.msg); break;  // station name or icy-name
    case Audio::evt_streamtitle: Serial.printf("stream title: %s\n", m.msg); break;
    case Audio::evt_icylogo: Serial.printf("icy logo: ... %s\n", m.msg); break;
    case Audio::evt_icydescription: Serial.printf("icy descr: .. %s\n", m.msg); break;
    case Audio::evt_image:
      for (int i = 0; i < m.vec1.size(); i += 2) {
        Serial.printf("cover image:  segment %02i, pos %07lu, len %05lu\n", i / 2, m.vec1[i], m.vec1[i + 1]);
      }
      break;  // APIC
    case Audio::evt_lyrics: Serial.printf("sync lyrics:  %s\n", m.msg); break;
    case Audio::evt_log: Serial.printf("audio_logs:   %s\n", m.msg); break;
    default: Serial.printf("message:..... %s\n", m.msg); break;
  }*/
}

void listDir(fs::FS &fs, const char *dirname, uint8_t levels) {
  Serial.printf("Listing directory: %s\n", dirname);

  File root = fs.open(dirname);
  if (!root) {
    Serial.println("Failed to open directory");
    return;
  }
  if (!root.isDirectory()) {
    Serial.println("Not a directory");
    return;
  }

  File file = root.openNextFile();
  while (file) {
    if (file.isDirectory()) {
      Serial.print("  DIR : ");
      Serial.println(file.name());
      if (levels) {
        listDir(fs, file.path(), levels - 1);
      }
    }
    else {
      Serial.print("  FILE: ");
      Serial.print(file.name());
      Serial.print("  SIZE: ");
      Serial.println(file.size());
      //v_audioContent.insert(v_audioContent.begin(), strdup(file.path()));
    }
    file = root.openNextFile();
  }
  //Serial.printf("num files %i", v_audioContent.size());
  root.close();
  file.close();
}
#endif

void setup() {
  Serial.begin(115200);

  pinMode(LEFT_PIN, INPUT_PULLDOWN);
  pinMode(RIGHT_PIN, INPUT_PULLDOWN);
  pinMode(THRUST_PIN, INPUT_PULLDOWN);
  pinMode(FIRE_PIN, INPUT_PULLDOWN);

#ifdef USE_AUDIO
  Audio::audio_info_callback = my_audio_info;
#endif

  randomSeed(analogRead(0));

#ifdef USE_AUDIO
  if (!LittleFS.begin(true, "/littlefs", 10, "littlefs")) {
    Serial.println("LittleFS mount failed");
    return;
  }

  listDir(LittleFS, "/", 5);
#endif

  // Updating the display, by sending the canvas to the display) is the
  // biggest time hog in the whole sketch. So we want to send as fast as
  // we can.
  //
  tft.begin(80000000);

  lastMicros = micros();

  leaderBoard.begin();
  playground.begin();
  playground.resetGame();
  playground.createSomeRocks(3);

  gameStatus = DEMO_MODE;

  playground.enableButtons();

  delayTime = millis() + 1500;

  tft.fillRect(0, 0, 240, 240, 0);

#ifdef USE_AUDIO
  audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  audio.setVolume(15);

  audio.connecttoFS(LittleFS, "/turn_off_computer.wav");
#endif
}

unsigned long xx = 10000;

void loop() {

#ifdef USE_AUDIO
  audio.loop();
  vTaskDelay(1);

  if (millis() > xx) {
    xx += 1000;
    audio.connecttoFS(LittleFS, "/sounds/beat4.wav");
  }
#endif

  currentMicros = micros();

  if (currentMicros < lastMicros) {
    currentMicros += (ulMax - lastMicros);
    lastMicros = 0;
  }

  // This affects the overral speed of the animations.
  //
  deltaTime = (float)(currentMicros - lastMicros) / 1000000.0f;

  lastMicros = currentMicros;

  lastMillis = currentMillis;
  currentMillis = millis();

  float fps = 1000.0f / (float)(currentMillis - lastMillis);

  playground.update(deltaTime);
  playground.checkForCollisions();
  playground.draw(deltaTime, fps);

  switch (gameStatus) {
    case DEMO_MODE:
      if (playground.anyButtonPressed()) {
        playground.disableButtons();
        playground.resetGame();
        playground.clearRocks();

        playground.setStatus(PS_PLAYING);

        delayTime = currentMillis;

        gameStatus = START_PLAYING;
      }
      break;

    case START_PLAYING:
      if (millisSince(delayTime) > 2000) {
        playground.createSomeRocks(3);
        gameStatus = PLAYING;
      }
      break;

    case PLAYING:
      if (playground.livesLeft() == 0) {
        if (playground.isHighScore()) {
          playground.setStatus(PS_GETTING_HI_NAME);
          playground.startRecordingHighScore();

          gameStatus = RECORDING_HIGH_SCORE;
        }
        else {
          playground.setStatus(PS_IDLE);
          playground.enableButtons();
          gameStatus = DEMO_MODE;
        }
      }
      else if (playground.getRockCount() == 0) {
        gameStatus = BOARD_CLEAR_WAITING_FOR_OBJECTS;
        delayTime = currentMillis;
      }
      break;

    case RECORDING_HIGH_SCORE:
      if (playground.recordHighScore()) {
        gameStatus = DEMO_MODE;
        playground.setStatus(PS_IDLE);
        playground.enableButtons();
      }
      break;

    case BOARD_CLEAR_WAITING_FOR_OBJECTS:
      if (millisSince(delayTime) > 5000 || (playground.getRockCount() == 0 && playground.getMissileCount() == 0 && playground.getParticleCount() == 0)) {
        gameStatus = BOARD_CLEAR_DELAY;

        delayTime = currentMillis;
      }
      break;

    case BOARD_CLEAR_DELAY:
      if (millisSince(delayTime) > 4000) {
        playground.increaseLevel();
        playground.createSomeRocks(3);

        gameStatus = PLAYING;
      }
      break;
  }
}

/*unsigned long aged(unsigned long startTime, unsigned long maxAge) {
  unsigned long timePassed;

  if (currentMillis < startTime)
    timePassed = ulMax - startTime + currentMillis;
  else
    timePassed = currentMillis - startTime;

  return timePassed >= maxAge;
}*/
