#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoJson.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

#define LDR_PIN PA0
#define THERMISTOR_PIN PA1

void setup() {
    Serial.begin(115200);
    Wire.begin();

    if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
        for(;;);
    }

    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    analogReadResolution(12);
}

void loop() {
    float tempC = ((analogRead(THERMISTOR_PIN) / 4095.0) * 50.0);
    int light = (analogRead(LDR_PIN) / 4095.0) * 100;

    display.clearDisplay();
    display.setCursor(0,0);
    display.print("T: "); display.print(tempC, 1); display.println(" C");
    display.print("L: "); display.print(light); display.println(" %");
    display.display();

    StaticJsonDocument<128> doc;
    doc["node"] = "stm32-alpha";
    doc["temp"] = tempC;
    doc["light"] = light;

    serializeJson(doc, Serial);
    Serial.println();

    delay(1000);
}