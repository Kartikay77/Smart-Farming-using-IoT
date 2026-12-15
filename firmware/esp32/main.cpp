#include <Arduino.h>
#include <DHT.h>
#include <esp_sleep.h>
#include "control.h"
#ifndef FARM_DHT_TYPE
#define FARM_DHT_TYPE DHT22
#endif
#ifndef FARM_SLEEP_SECONDS
#define FARM_SLEEP_SECONDS 0
#endif
constexpr int DHT_PIN=4, SOIL_PIN=34, LED_PIN=2, BUZZER=27;
constexpr int WET=800, DRY=3000;
DHT dht(DHT_PIN,FARM_DHT_TYPE);
uint32_t lastSample=0;
bool alertActive=false;
void setup(){
  Serial.begin(115200);
  pinMode(LED_PIN,OUTPUT); pinMode(BUZZER,OUTPUT);
  digitalWrite(LED_PIN,LOW); digitalWrite(BUZZER,LOW);
  analogReadResolution(12); dht.begin();
}
void loop(){
  uint32_t now=millis();
  if(now-lastSample>=2500){
    lastSample=now;
    float t=dht.readTemperature(), h=dht.readHumidity();
    int raw=analogRead(SOIL_PIN);
    float soil=farm::moisture(raw,WET,DRY);
    auto a=farm::alerts(t,h,soil);
    alertActive=a.sensor||a.dry||a.hot||a.lowHumidity;
    Serial.print("{\"temp_c\":");
    if(a.sensor) Serial.print("null"); else Serial.print(t,2);
    Serial.print(",\"humidity\":");
    if(a.sensor) Serial.print("null"); else Serial.print(h,2);
    Serial.printf(",\"soil_pct\":%.1f,\"soil_raw\":%d,\"sensor_error\":%s,\"alert\":%s}\n",
      soil,raw,a.sensor?"true":"false",alertActive?"true":"false");
    if(FARM_SLEEP_SECONDS>0){
      digitalWrite(LED_PIN,LOW); noTone(BUZZER); Serial.flush();
      esp_sleep_enable_timer_wakeup(uint64_t(FARM_SLEEP_SECONDS)*1000000ULL);
      esp_deep_sleep_start();
    }
  }
  static bool sounding=false;
  bool active=alertActive&&(now%1000<200);
  if(active!=sounding){
    sounding=active; digitalWrite(LED_PIN,active);
    if(active) tone(BUZZER,2000); else noTone(BUZZER);
  }
  delay(5);
}
