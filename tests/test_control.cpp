#include "control.h"
#include <cassert>
#include <limits>
int main(){
  using namespace farm;
  assert(moisture(800,800,3000)==100);
  assert(moisture(3000,800,3000)==0);
  assert(moisture(1900,800,3000)==50);
  assert(moisture(0,800,3000)==100&&moisture(4095,800,3000)==0);
  assert(moisture(5,5,5)<0);
  auto a=alerts(std::numeric_limits<float>::quiet_NaN(),-1,50);
  assert(a.sensor&&!a.lowHumidity&&!a.hot&&!a.dry);
  a=alerts(36,29,34);assert(!a.sensor&&a.hot&&a.lowHumidity&&a.dry);
  assert(pumpDemand(Mode::Auto,false,false,36,false));
  assert(pumpDemand(Mode::Auto,false,true,37.5,false));
  assert(!pumpDemand(Mode::Auto,false,false,37.5,false));
  assert(!pumpDemand(Mode::Auto,false,true,39,false));
  assert(pumpDemand(Mode::Manual,true,false,90,true));
  assert(!pumpDemand(Mode::Manual,true,true,20,false));
  assert(!pumpDemand(Mode::Off,true,true,10,true));
  assert(!pumpDemand(Mode::Auto,false,true,-1,false));
}
