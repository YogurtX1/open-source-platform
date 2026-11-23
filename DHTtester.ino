#include "DHT.h"

#define DHTPIN 2
#define DHTTYPE DHT11

#define LEDPIN 13            // LED 引脚（Uno 板载 LED，可改）
#define TEMP_THRESHOLD 25.0  // 温度阈值（℃）

DHT dht(DHTPIN, DHTTYPE);

unsigned long lastRead   = 0;
unsigned long lastBlink  = 0;
bool  ledState   = false;
float lastTemp   = 0.0;      // 最近一次有效温度

void setup() {
  Serial.begin(9600);
  Serial.println(F("DHTxx test!"));

  pinMode(LEDPIN, OUTPUT);
  digitalWrite(LEDPIN, LOW);

  dht.begin();
}

void loop() {
  unsigned long now = millis();

  // ---- 每 2 秒读一次传感器（非阻塞）----
  if (now - lastRead >= 2000) {
    lastRead = now;

    float h = dht.readHumidity();
    float t = dht.readTemperature();
    float f = dht.readTemperature(true);

    if (isnan(h) || isnan(t) || isnan(f)) {
      Serial.println(F("Failed to read from DHT sensor!"));
      // 不 return，保留 lastTemp，闪烁照常
    } else {
      lastTemp = t;
      float hif = dht.computeHeatIndex(f, h);
      float hic = dht.computeHeatIndex(t, h, false);

      Serial.print(F("GGG: "));
      Serial.print(F("Humidity: "));
      Serial.print(h);
      Serial.print(F("%  Temperature: "));
      Serial.print(t);
      Serial.print(F("°C "));
      Serial.print(f);
      Serial.print(F("°F  Heat index: "));
      Serial.print(hic);
      Serial.print(F("°C "));
      Serial.print(hif);
      Serial.println(F("°F"));
    }
  }

  // ---- LED 闪烁（非阻塞）----
  // > 阈值：周期 500 ms；≤ 阈值：周期 1000 ms
  unsigned long period = (lastTemp > TEMP_THRESHOLD) ? 500UL : 1000UL;

  if (now - lastBlink >= period / 2) {
    lastBlink = now;
    ledState = !ledState;
    digitalWrite(LEDPIN, ledState);
  }
}