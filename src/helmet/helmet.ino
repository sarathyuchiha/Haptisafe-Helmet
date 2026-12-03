#include <esp_now.h>
#include <WiFi.h>

// Data structure (must match TX)
bool isConnected = false;
typedef struct {
  float leftDist;
  float rightDist;
} message_t;

message_t data;

// ERM pins
#define ERM_L 33
#define ERM_R 32
#define RED_LED 13
#define GREEN_LED 2

int threshold = 150;

// PWM setup
#define PWM_FREQ 5000
#define PWM_RES 8

#define CH_L 0
#define CH_R 1

// Timing
unsigned long lastTimeL = 0;
unsigned long lastTimeR = 0;

unsigned long lastReceiveTime = 0;
const unsigned long CONNECTION_TIMEOUT=3000;

// ---------- PWM Mapping (REDUCED) ----------
int getPWM(float dist) {
  if (dist <= 0 || dist > threshold) return 0;

  int pwm = map(dist, threshold, 10, 30, 120);  // reduced range
  return constrain(pwm, 30, 120);
}

// ---------- Interval Mapping (SLOWER) ----------
int getInterval(float dist) {
  if (dist <= 0 || dist > threshold) return 800;

  int interval = map(dist, threshold, 10, 700, 150); // slower pulses
  return constrain(interval, 150, 700);
}

// Receive callback
void onReceive(const uint8_t * mac, const uint8_t *incomingData, int len) {
  lastReceiveTime=millis();
  
  memcpy(&data, incomingData, sizeof(data));

  lastReceiveTime=millis();
  isConnected=true;

  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, HIGH);
  Serial.print("L: ");
  Serial.print(data.leftDist);
  Serial.print("  R: ");
  Serial.println(data.rightDist);
}

void setup() {
  Serial.begin(115200);

  

  pinMode(ERM_L, OUTPUT);
  pinMode(ERM_R, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);

  digitalWrite(RED_LED, HIGH);
  digitalWrite(GREEN_LED, LOW);

  // PWM setup
  ledcSetup(CH_L, PWM_FREQ, PWM_RES);
  ledcAttachPin(ERM_L, CH_L);

  ledcSetup(CH_R, PWM_FREQ, PWM_RES);
  ledcAttachPin(ERM_R, CH_R);

  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW Init Failed");
    return;
  }

  esp_now_register_recv_cb(onReceive);
}

void loop() {
  if(millis()-lastReceiveTime>CONNECTION_TIMEOUT){
    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, LOW);

    data.leftDist=-1;
    data.rightDist=-1;

    ledcWrite(CH_L,0);
    ledcWrite(CH_R,0);

    
  }

  int pwmL = getPWM(data.leftDist);
  int pwmR = getPWM(data.rightDist);

  int intervalL = getInterval(data.leftDist);
  int intervalR = getInterval(data.rightDist);

  unsigned long currentTime = millis();

  int onTime = 60; // short vibration burst

  // -------- LEFT MOTOR --------
  if (pwmL > 0) {
    if (currentTime - lastTimeL >= intervalL) {
      ledcWrite(CH_L, pwmL);
      delay(onTime);                // short ON
      ledcWrite(CH_L, 0);
      lastTimeL = currentTime;
    }
  } else {
    ledcWrite(CH_L, 0);
  }

  // -------- RIGHT MOTOR --------
  if (pwmR > 0) {
    if (currentTime - lastTimeR >= intervalR) {
      ledcWrite(CH_R, pwmR);
      delay(onTime);                // short ON
      ledcWrite(CH_R, 0);
      lastTimeR = currentTime;
    }
  } else {
    ledcWrite(CH_R, 0);
  }
}