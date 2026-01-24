#include <Arduino.h>
#include <BLEGamepadClient.h>
#include <U8g2lib.h>
#include <Wire.h>


XboxController controller;

// there is no 72x40 constructor in u8g2 hence the 72x40 screen is mapped in the middle of the 132x64 pixel buffer of the SSD1306 controller
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, 6, 5);
int width = 72;
int height = 40;
int xOffset = 28; // = (132-w)/2
int yOffset = 24; // = (64-h)/2
int size =39;
float throtle = 0.0;
float targetThrotle = 0.0;
int i = 0;
int delta = size / 2 - size / 5;
int x;
int y;
int mode = 1; // 0: direct , 1: smooth , 2: additive

#define THROTLE_MAX 1.0
#define THROTLE_min 0.0

void onValueChanged(XboxControlsState &s) {
  // SRC: https://github.com/tbekas/BLE-Gamepad-Client/blob/0.11.0/src/xbox/XboxControlsState.cpp#L39
  Serial.printf("lx:%.2f,ly:%.2f,rx:%.2f,ry:%.2f\n",
    s.leftStickX, s.leftStickY, s.rightStickX, s.rightStickY);

  x = (int)(s.leftStickX * delta); // s.leftStickX -->  -1..1 ; delta 40/2 -> 20 ;  40/5  -> 8  20 -8  --> -12...12
  y = (int)(s.leftStickY * delta);
  targetThrotle = s.rightTrigger - s.leftTrigger;

  // mode switch - press A button to switch modes
  if (s.buttonA != 0) {
    mode = (mode + 1) % 3;  // mode 0 --> mode + 1 -> 1 --> 1 % 3 --> 1
  }
  
}



void myprogi(int x, int y, int throtle) {
  u8g2.clearBuffer(); // clear the internal memory
  u8g2.drawFrame(xOffset + 0, yOffset + 0, 10, throtle); //draw a frame around the border
  u8g2.drawCircle(xOffset + width/2, yOffset + height/2, size / 2, U8G2_DRAW_ALL);
  u8g2.drawCircle(xOffset + width/2 + x, yOffset + height/2 + y, size / 5, U8G2_DRAW_ALL);

  u8g2.sendBuffer(); // transfer internal memory to the display
  

}

void setup(void) {
  Serial.begin(9600);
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

  // if ( (i % 12) == 0) {
  //   Serial.printf("ping");
  // }
}