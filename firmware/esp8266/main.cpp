#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <WiFiClientSecureBearSSL.h>
#include <PubSubClient.h>
#include <time.h>
#include "control.h"
#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif
constexpr int LED_PIN=D6, LDR_PIN=D1, PUMP_PIN=D0;
constexpr int WET=0, DRY=1023;
constexpr uint32_t SAMPLE_MS=1000, RETRY_MS=15000, PUBLISH_MS=15000;
constexpr uint32_t MANUAL_MS=30000, MAX_PUMP_MS=60000, REST_MS=30000;
BearSSL::WiFiClientSecure transport;
PubSubClient mqtt(transport);
farm::Mode pumpMode=farm::Mode::Auto, lightMode=farm::Mode::Auto;
bool pump=false, light=false, manualPump=false, manualLight=false, cooling=false;
uint32_t pumpCommand=0, lightCommand=0, pumpStarted=0, restStarted=0;
uint32_t sampled=0, retried=0, published=0;
float soil=-1;
String prefix=String(AIO_USER)+"/feeds/";
void command(char* topic,byte* payload,unsigned int length){
  if(length>8) return;
  String value; for(unsigned i=0;i<length;i++) value+=(char)payload[i];
  bool isPump=String(topic)==prefix+"pump";
  if(!isPump&&String(topic)!=prefix+"led") return;
  auto &mode=isPump?pumpMode:lightMode;
  auto &manual=isPump?manualPump:manualLight;
  auto &stamp=isPump?pumpCommand:lightCommand;
  if(value=="AUTO"){mode=farm::Mode::Auto;manual=false;}
  else if(value=="OFF"){mode=farm::Mode::Off;manual=false;}
  else if(value=="MANUAL"||value=="ON"){mode=farm::Mode::Manual;manual=value=="ON";stamp=millis();}
}
void setup(){
  digitalWrite(PUMP_PIN,LOW);pinMode(PUMP_PIN,OUTPUT);
  digitalWrite(LED_PIN,LOW);pinMode(LED_PIN,OUTPUT);pinMode(LDR_PIN,INPUT);
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);
  if(strlen(WIFI_SSID)) WiFi.begin(WIFI_SSID,WIFI_PASSWORD);
  configTime(0,0,"pool.ntp.org","time.nist.gov");
  static BearSSL::X509List trust(AIO_ROOT_CA);
  if(strlen(AIO_ROOT_CA)) transport.setTrustAnchors(&trust);
  transport.setTimeout(1500);
  mqtt.setServer("io.adafruit.com",8883);mqtt.setSocketTimeout(2);mqtt.setCallback(command);
}
void localControl(uint32_t now){
  if(now-sampled>=SAMPLE_MS||soil<0){
    sampled=now;soil=farm::moisture(analogRead(A0),WET,DRY);
  }
  if(cooling&&now-restStarted>=REST_MS) cooling=false;
  bool demand=farm::pumpDemand(pumpMode,manualPump,pump,soil,mqtt.connected()&&now-pumpCommand<MANUAL_MS);
  if(pump&&now-pumpStarted>=MAX_PUMP_MS){cooling=true;restStarted=now;}
  bool next=demand&&!cooling;
  if(next&&!pump) pumpStarted=now;
  pump=next;digitalWrite(PUMP_PIN,pump?HIGH:LOW);
  light=lightMode==farm::Mode::Auto?digitalRead(LDR_PIN)==LOW:
    lightMode==farm::Mode::Manual&&manualLight&&mqtt.connected()&&now-lightCommand<MANUAL_MS;
  digitalWrite(LED_PIN,light?HIGH:LOW);
}
void loop(){
  uint32_t now=millis();localControl(now);
  // Never start a potentially blocking reconnect while the pump is energized.
  if(!mqtt.connected()&&!pump&&WiFi.status()==WL_CONNECTED&&strlen(AIO_USER)&&strlen(AIO_KEY)&&strlen(AIO_ROOT_CA)&&time(nullptr)>1700000000&&now-retried>=RETRY_MS){
    retried=now;
    String id="farm-"+String(ESP.getChipId(),HEX);
    if(mqtt.connect(id.c_str(),AIO_USER,AIO_KEY)){
      mqtt.subscribe((prefix+"pump").c_str());mqtt.subscribe((prefix+"led").c_str());
    }
  }
  if(mqtt.connected()){
    // Network operations are bounded but not hard real-time; hardware interlocks remain necessary.
    mqtt.loop();
    if(now-published>=PUBLISH_MS){
      published=now;char value[16];snprintf(value,sizeof value,"%.1f",soil);
      mqtt.publish((prefix+"agriculturedata").c_str(),value);
    }
  }
  delay(5);
}
