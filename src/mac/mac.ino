#include <WiFi.h>
#include <esp_wifi.h>

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.print(WiFi.macAddress());

}

void loop() {
  // put your main code here, to run repeatedly:
Serial.println(WiFi.macAddress());

}
