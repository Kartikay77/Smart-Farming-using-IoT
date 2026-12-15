#pragma once
#include <cmath>
namespace farm {
constexpr float TEMP_HIGH=35, HUM_LOW=30, SOIL_LOW=35, PUMP_ON=37, PUMP_OFF=38;
inline float moisture(int raw,int wet,int dry) {
  if(wet==dry) return -1;
  float p=100.0f*(dry-raw)/(dry-wet);
  return p<0?0:p>100?100:p;
}
struct Alerts { bool sensor, dry, hot, lowHumidity; };
inline Alerts alerts(float t,float h,float soil) {
  bool valid=std::isfinite(t)&&std::isfinite(h)&&h>=0&&h<=100;
  return {!valid,soil>=0&&soil<SOIL_LOW,valid&&t>TEMP_HIGH,valid&&h<HUM_LOW};
}
enum class Mode { Auto, Manual, Off };
inline bool pumpDemand(Mode mode,bool manual,bool previous,float soil,bool manualFresh) {
  if(!std::isfinite(soil)||soil<0||soil>100||mode==Mode::Off) return false;
  if(mode==Mode::Manual) return manual&&manualFresh;
  return soil<PUMP_ON?true:soil>PUMP_OFF?false:previous;
}
}
