#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, 6, 5);

constexpr uint32_t SERIAL_BAUD = 115200;
constexpr uint32_t INPUT_TIMEOUT_MS = 250;
constexpr int SCREEN_WIDTH = 72;
constexpr int SCREEN_HEIGHT = 40;
constexpr int SCREEN_X = 28;
constexpr int SCREEN_Y = 24;
constexpr int STICK_RADIUS = 19;

float throttle = 0.0f;
float targetThrottle = 0.0f;
float leftX = 0.0f;
float leftY = 0.0f;
uint32_t buttons = 0;
uint32_t lastInputMs = 0;
bool previousA = false;
uint8_t mode = 1;
char inputBuffer[128];
size_t inputLength = 0;

void applyButtons(uint32_t buttonBits) {
  buttons = buttonBits;
  bool pressedA = (buttons & 1U) != 0;
  if (pressedA && !previousA) {
    mode = (mode + 1) % 3;
  }
  previousA = pressedA;
}

void applyInput(const char *line) {
  unsigned long sequence;
  unsigned long buttonBits;
  if (sscanf(line, "BTN,%lu,%lu", &sequence, &buttonBits) == 2) {
    applyButtons(static_cast<uint32_t>(buttonBits));
    lastInputMs = millis();
    return;
  }

  float lx, ly, rx, ry, lt, rt;
  if (sscanf(line, "JOY,%lu,%f,%f,%f,%f,%f,%f,%lu",
             &sequence, &lx, &ly, &rx, &ry, &lt, &rt, &buttonBits) != 8) {
    return;
  }

  leftX = constrain(lx, -1.0f, 1.0f);
  leftY = constrain(ly, -1.0f, 1.0f);
  targetThrottle = constrain(rt, 0.0f, 1.0f) - constrain(lt, 0.0f, 1.0f);
  applyButtons(static_cast<uint32_t>(buttonBits));
  lastInputMs = millis();
}

void readSerial() {
  while (Serial.available() > 0) {
    char character = static_cast<char>(Serial.read());
    if (character == '\n') {
      inputBuffer[inputLength] = '\0';
      applyInput(inputBuffer);
      inputLength = 0;
    } else if (character != '\r' && inputLength < sizeof(inputBuffer) - 1) {
      inputBuffer[inputLength++] = character;
    } else if (inputLength >= sizeof(inputBuffer) - 1) {
      inputLength = 0;
    }
  }
}

void updateThrottle() {
  if (millis() - lastInputMs > INPUT_TIMEOUT_MS) {
    targetThrottle = 0.0f;
    leftX = 0.0f;
    leftY = 0.0f;
    throttle = 0.0f;
  }
  float factor = mode == 0 ? 1.0f : (mode == 1 ? 0.02f : 0.03f);
  if (mode == 2) {
    throttle += factor * targetThrottle;
  } else {
    throttle += factor * (targetThrottle - throttle);
  }
  throttle = constrain(throttle, 0.0f, 1.0f);
}

void drawDisplay() {
  u8g2.clearBuffer();
  u8g2.drawFrame(SCREEN_X, SCREEN_Y, 10, static_cast<int>(throttle * 40.0f));
  u8g2.drawCircle(SCREEN_X + SCREEN_WIDTH / 2, SCREEN_Y + SCREEN_HEIGHT / 2,
                  STICK_RADIUS, U8G2_DRAW_ALL);
  u8g2.drawCircle(SCREEN_X + SCREEN_WIDTH / 2 + static_cast<int>(leftX * 12.0f),
                  SCREEN_Y + SCREEN_HEIGHT / 2 + static_cast<int>(leftY * 12.0f),
                  8, U8G2_DRAW_ALL);
  u8g2.sendBuffer();
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  Wire.setTimeOut(20);
  u8g2.begin();
  u8g2.setContrast(127);
  u8g2.setBusClock(400000);
  lastInputMs = millis();
  drawDisplay();
}

void loop() {
  readSerial();
  static uint32_t lastUpdateMs = 0;
  if (millis() - lastUpdateMs >= 33) {
    lastUpdateMs = millis();
    updateThrottle();
    drawDisplay();
  }
}
