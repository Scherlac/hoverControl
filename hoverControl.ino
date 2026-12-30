#include <Arduino.h>
#include <BLEGamepadClient.h>
#include <Adafruit_VL53L0X.h>
#include <DFRobot_BMI160.h>
#include <U8g2lib.h>
#include <Wire.h>

constexpr uint8_t I2C_SDA_PIN = 5;
constexpr uint8_t I2C_SCL_PIN = 6;
constexpr uint8_t SERVO_PIN = 0;
constexpr uint8_t ESC_PIN = 1;
constexpr uint8_t BMI160_I2C_ADDRESS = 0x68;
constexpr uint32_t SENSOR_UPDATE_INTERVAL_MS = 50;
constexpr uint32_t SENSOR_LOG_INTERVAL_MS = 500;
constexpr uint32_t ESC_ARM_DELAY_MS = 3000;
constexpr int SERVO_CENTER_US = 1500;
constexpr int ESC_MIN_US = 1000;
constexpr int ESC_MAX_US = 2000;
constexpr uint8_t PWM_RESOLUTION_BITS = 14;
constexpr uint32_t PWM_DUTY_MAX = (1UL << PWM_RESOLUTION_BITS) - 1;

XboxController controller;
Adafruit_VL53L0X tof;
DFRobot_BMI160 bmi160;
bool tofReady = false;
bool tofDiagnosticActive = false;
bool bmiReady = false;
uint16_t tofDistanceMm = 0;
uint8_t tofRangeStatus = 255;
int8_t tofDriverStatus = 0;
int16_t bmiData[6] = {};

// there is no 72x40 constructor in u8g2 hence the 72x40 screen is mapped in the middle of the 132x64 pixel buffer of the SSD1306 controller
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(
  U8G2_R0, U8X8_PIN_NONE, I2C_SCL_PIN, I2C_SDA_PIN);
int width = 72;
int height = 40;
int xOffset = 28; // = (132-w)/2
int yOffset = 24; // = (64-h)/2
int size =39;
float throtle = 0.0;
float targetThrotle = 0.0;
int targetServoUs = SERVO_CENTER_US;
uint32_t lastControllerInputMs = 0;
uint32_t escArmRequestMs = 0;
bool escArmed = false;
bool previousArmButton = false;
bool previousModeButton = false;
int i = 0;
int delta = size / 2 - size / 5;
int x;
int y;
int mode = 1; // 0: direct , 1: smooth , 2: additive

#define THROTLE_MAX 1.0
#define THROTLE_min 0.0

uint32_t pulseToDuty(int pulseUs) {
  return (pulseUs * PWM_DUTY_MAX) / 20000UL;
}

void onValueChanged(XboxControlsState &s) {
  // SRC: https://github.com/tbekas/BLE-Gamepad-Client/blob/0.11.0/src/xbox/XboxControlsState.cpp#L39
  Serial.printf("lx:%.2f,ly:%.2f,rx:%.2f,ry:%.2f\n",
    s.leftStickX, s.leftStickY, s.rightStickX, s.rightStickY);

  x = (int)(s.leftStickX * delta); // s.leftStickX -->  -1..1 ; delta 40/2 -> 20 ;  40/5  -> 8  20 -8  --> -12...12
  y = (int)(s.leftStickY * delta);
  targetThrotle = s.rightTrigger - s.leftTrigger;
  targetServoUs = constrain(
    SERVO_CENTER_US + (int)(s.leftStickX * 500.0f), 1000, 2000);
  lastControllerInputMs = millis();

  if (s.buttonB && !previousArmButton) {
    if (escArmed) {
      escArmed = false;
      targetThrotle = 0.0;
      Serial.println("ESC disarmed");
    } else if (s.rightTrigger <= 0.05f && s.leftTrigger <= 0.05f) {
      escArmRequestMs = millis();
      escArmed = true;
      Serial.println("ESC arm requested; throttle must remain at minimum");
    } else {
      Serial.println("ESC arm rejected: release right trigger first");
    }
  }
  previousArmButton = s.buttonB;

  // mode switch - press A button to switch modes
  if (s.buttonA && !previousModeButton) {
    mode = (mode + 1) % 3;  // mode 0 --> mode + 1 -> 1 --> 1 % 3 --> 1
  }
  previousModeButton = s.buttonA;
  
}

void setupActuators() {
  if (!ledcAttach(SERVO_PIN, 50, PWM_RESOLUTION_BITS) ||
      !ledcAttach(ESC_PIN, 50, PWM_RESOLUTION_BITS)) {
    Serial.println("PWM setup failed; outputs remain disabled");
    return;
  }
  ledcWrite(SERVO_PIN, pulseToDuty(SERVO_CENTER_US));
  ledcWrite(ESC_PIN, pulseToDuty(ESC_MIN_US));
  Serial.println("Servo centered; ESC output held at minimum");
}

void updateActuators() {
  const uint32_t now = millis();
  const bool controllerTimedOut = !controller.isConnected();

  const int servoPulseUs = controllerTimedOut ? SERVO_CENTER_US : targetServoUs;
  ledcWrite(SERVO_PIN, pulseToDuty(servoPulseUs));

  if (controllerTimedOut) {
    escArmed = false;
    targetThrotle = 0.0;
    throtle = 0.0;
  }

  int escPulseUs = ESC_MIN_US;
  if (escArmed && now - escArmRequestMs >= ESC_ARM_DELAY_MS) {
    escPulseUs = ESC_MIN_US +
      (int)(constrain(throtle, 0.0f, 1.0f) * (ESC_MAX_US - ESC_MIN_US));
  }
  ledcWrite(ESC_PIN, pulseToDuty(escPulseUs));
}



void myprogi(int x, int y, int throtle) {
  u8g2.clearBuffer(); // clear the internal memory
  u8g2.drawFrame(xOffset + 0, yOffset + 0, 10, throtle); //draw a frame around the border
  u8g2.drawCircle(xOffset + width/2, yOffset + height/2, size / 2, U8G2_DRAW_ALL);
  u8g2.drawCircle(xOffset + width/2 + x, yOffset + height/2 + y, size / 5, U8G2_DRAW_ALL);

  u8g2.sendBuffer(); // transfer internal memory to the display
  

}

void scanI2cBus() {
  uint8_t deviceCount = 0;
  Serial.println("I2C scan on SDA=GPIO5 SCL=GPIO6");
  for (uint8_t address = 1; address < 128; address++) {
    Wire.beginTransmission(address);
    uint8_t error = Wire.endTransmission();
    if (error == 0) {
      Serial.printf("I2C device found at 0x%02X\n", address);
      deviceCount++;
    }
  }
  Serial.printf("I2C scan complete: %u device(s)\n", deviceCount);
}

void setupSensors() {
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setClock(100000);
  Wire.setTimeOut(100);
  scanI2cBus();

  tofReady = tof.begin(VL53L0X_I2C_ADDR, true, &Wire,
    Adafruit_VL53L0X::VL53L0X_SENSE_LONG_RANGE);
  if (!tofReady) {
    // Some modules need a short settling period before reference-SPAD calibration.
    delay(100);
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    Wire.setClock(100000);
    tofReady = tof.begin(VL53L0X_I2C_ADDR, true, &Wire,
      Adafruit_VL53L0X::VL53L0X_SENSE_LONG_RANGE);
  }
  if (tofReady) {
    tofDiagnosticActive = tof.startRangeContinuous(SENSOR_UPDATE_INTERVAL_MS);
    Serial.printf("VL53L0X ready, continuous ranging: %s\n",
      tofDiagnosticActive ? "started" : "failed");
  } else {
    Serial.printf("VL53L0X initialization failed, status: %d\n", tof.Status);
    tofDiagnosticActive = tof.startRangeContinuous(SENSOR_UPDATE_INTERVAL_MS);
    Serial.printf("VL53L0X diagnostic ranging after init failure: %s\n",
      tofDiagnosticActive ? "started" : "failed");
  }

  // DFRobot_BMI160::I2cInit() calls Wire.begin() without ESP32 pin arguments.
  // Restore the board's I2C pins immediately after initialization.
  uint8_t bmiAddress = BMI160_I2C_ADDRESS;
  bmiReady = bmi160.I2cInit(bmiAddress) == BMI160_OK;
  if (!bmiReady) {
    bmiAddress = 0x69;
    bmiReady = bmi160.I2cInit(bmiAddress) == BMI160_OK;
  }
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  if (bmiReady) {
    Serial.printf("BMI160 ready at 0x%02X\n", bmiAddress);
  } else {
    Serial.println("BMI160 initialization failed; check address 0x68/0x69");
  }
}

void updateSensors() {
  if (tofDiagnosticActive && tof.isRangeComplete()) {
    tofDriverStatus = tof.Status;
    if (tofDriverStatus != 0) {
      tofDistanceMm = 0;
    } else {
      tofRangeStatus = tof.readRangeStatus();
      tofDistanceMm = tof.readRangeResult();
      tofDriverStatus = tof.Status;
      if (tofRangeStatus != 0 || tofDistanceMm > 2000) {
        tofDistanceMm = 0;
      }
    }
  }

  if (bmiReady) {
    int8_t result = bmi160.getAccelGyroData(bmiData);
    if (result != BMI160_OK) {
      Serial.printf("BMI160 read failed: %d\n", result);
    }
  }
}

void logSensors() {
  Serial.printf("tof:%umm status:%u driver:%d gyro:%d,%d,%d accel:%d,%d,%d\n",
    tofDistanceMm,
    tofRangeStatus,
    tofDriverStatus,
    bmiData[0], bmiData[1], bmiData[2],
    bmiData[3], bmiData[4], bmiData[5]);
}

void setup(void) {
  Serial.begin(9600);
  setupActuators();
  setupSensors();
  controller.begin();
  controller.onValueChanged(onValueChanged);
  u8g2.begin();
  u8g2.setContrast(127); // set contrast to maximum 
  u8g2.setBusClock(400000); //400kHz I2C 
  u8g2.setDrawColor(255);
  u8g2.setFont(u8g2_font_ncenB10_tr);

  myprogi(0, 0, 0);

}

void loop() {

  delay(1);
  i++;

  static uint32_t lastSensorUpdateMs = 0;
  static uint32_t lastSensorLogMs = 0;
  uint32_t now = millis();
  if (now - lastSensorUpdateMs >= SENSOR_UPDATE_INTERVAL_MS) {
    lastSensorUpdateMs = now;
    updateSensors();
  }
  if (now - lastSensorLogMs >= SENSOR_LOG_INTERVAL_MS) {
    lastSensorLogMs = now;
    logSensors();
  }
 
  if ((i % 33) == 0) {
    // 0.033 sec
    float update_factor = 0.03;

    if (mode == 0) {
      // direct
      throtle = targetThrotle;
    } else if (mode == 1) {
      // smooth
      update_factor = 0.02;
      throtle = (1.0 - update_factor) * throtle + update_factor * targetThrotle;
    } else if (mode == 2) {
      // additive
      update_factor = 0.03;
      throtle = throtle + update_factor * targetThrotle;
    } 

    // limits

    if (throtle > THROTLE_MAX) {
      throtle = THROTLE_MAX;
    }

    if (throtle < THROTLE_min) {
      throtle = THROTLE_min;
    }

  }

  if ((i % 100) == 0) {
    // 0.1 sec
    myprogi(-x, y, (int)(throtle*40.0));
  }

  updateActuators();

  // if ( (i % 12) == 0) {
  //   Serial.printf("ping");
  // }
}