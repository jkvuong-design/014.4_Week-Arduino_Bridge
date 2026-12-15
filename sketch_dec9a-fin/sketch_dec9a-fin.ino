#include <SPI.h>
#include <GxEPD2_BW.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSans12pt7b.h>

// Adjust CS, DC, RST, BUSY if you wired them to different digital pins
static const uint8_t EPD_CS   = 10;
static const uint8_t EPD_DC   = 9;
static const uint8_t EPD_RST  = 8;
static const uint8_t EPD_BUSY = 7;

// 2.13" V4 black/white (250x122) in GxEPD2; use GxEPD2_213_B74 if your GxEPD2 version uses that name
GxEPD2_BW<GxEPD2_213_BN, GxEPD2_213_BN::HEIGHT> display(
  GxEPD2_213_BN(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY)
);

String serialLine = "";
bool darkMode = true; // Default: black background, white text

uint16_t bgColor() {
  return darkMode ? GxEPD_BLACK : GxEPD_WHITE;
}

uint16_t fgColor() {
  return darkMode ? GxEPD_WHITE : GxEPD_BLACK;
}

void flashWhite() {
  display.setRotation(1); // Landscape: 250 wide x 122 tall
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
  } while (display.nextPage());
}

void drawDisplayText(const String& msg) {
  display.setRotation(1); // Landscape: 250 wide x 122 tall
  display.setFullWindow();
  display.setFont(&FreeSansBold24pt7b);
  display.setTextColor(fgColor());

  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(msg.c_str(), 0, 0, &x1, &y1, &w, &h);

  int16_t cursorX = ((int16_t)display.width() - (int16_t)w) / 2 - x1;
  if (cursorX < 8) cursorX = 8;
  int16_t cursorY = 74;

  display.firstPage();
  do {
    display.fillScreen(bgColor());
    display.setCursor(cursorX, cursorY);
    display.print(msg);
  } while (display.nextPage());

  display.hibernate();
}

void handleSerialCommand(String line) {
  line.trim();
  if (line.length() == 0) return;

  if (line == "FLASH_WHITE") {
    flashWhite();
    return;
  }

  if (line.startsWith("MODE:")) {
    String modeVal = line.substring(5);
    modeVal.trim();
    modeVal.toUpperCase();
    darkMode = (modeVal != "LIGHT");
    return;
  }

  if (line.startsWith("TEXT:")) {
    String textVal = line.substring(5);
    textVal.trim();
    if (textVal.length() > 0) {
      drawDisplayText(textVal);
    }
    return;
  }

  // Fallback for plain text lines (such as item reveals)
  drawDisplayText(line);
}

void setup() {
  Serial.begin(9600);
  SPI.begin(); // Uses Nano ESP32 default SPI pins (D11/COPI, D13/SCK)
  display.init(9600, true, 50, false);
  darkMode = true;
  drawDisplayText("jan!!!");
}

void loop() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n') {
      handleSerialCommand(serialLine);
      serialLine = "";
    } else if (c != '\r') {
      serialLine += c;
    }
  }
}