#include <esp_now.h>
#include <WiFi.h>


uint8_t receiverMAC[] = {0xD4, 0xE9, 0xF4, 0x66, 0xFD, 0xCC};

// Sensor pins
#define TRIG_L 25
#define ECHO_L 33

#define TRIG_R 26
#define ECHO_R 32

// Data structure
typedef struct {
  float leftDist;
  float rightDist;
} message_t;

message_t data;

// Function to read distance
float readDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);

  if (duration == 0) return -1;

  return (duration * 0.0343) / 2;
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_L, OUTPUT);
  pinMode(ECHO_L, INPUT);

  pinMode(TRIG_R, OUTPUT);
  pinMode(ECHO_R, INPUT);

  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW Init Failed");
    return;
  }

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, receiverMAC, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer");
  } else {
    Serial.println("Peer added successfully");
  }
}

void loop() {

  float distanceL = readDistance(TRIG_L, ECHO_L);
  delay(50);  

  float distanceR = readDistance(TRIG_R, ECHO_R);
  delay(50);

  data.leftDist = distanceL;
  data.rightDist = distanceR;

  esp_now_send(receiverMAC, (uint8_t *)&data, sizeof(data));

  Serial.print("Sent → L: ");
  Serial.print(distanceL);
  Serial.print("  R: ");
  Serial.println(distanceR);

  delay(200);
}