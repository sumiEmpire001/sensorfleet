#include <iostream>
#include <limits>
#include "SensorFleet.h"
static int failures=0;
static void check(bool ok,const char* label){if(!ok){std::cerr<<"FAIL: "<<label<<std::endl;++failures;}}
int main(){
 using namespace sensorfleet;
 Fleet f;
 check(f.register_device("soil-1",20,80),"register valid device");
 check(!f.register_device("soil-1",20,80),"reject duplicate ID");
 check(!f.register_device("",20,80),"reject empty ID");
 check(!f.register_device("bad",80,20),"reject inverted bounds");
 check(f.ingest("soil-1",18,0xFFFFFF00UL).status==Status::Alert,"first alert sample");
 check(f.ingest("soil-1",82,0xFFFFFFF0UL).status==Status::Alert,"second alert sample");
 check(f.ingest("soil-1",50,0x00000020UL).status==Status::Normal,"accept timestamp rollover");
 check(f.ingest("soil-1",50,0x00000020UL).status==Status::Invalid,"reject duplicate timestamp");
 check(f.ingest("soil-1",50,0x0000001FUL).status==Status::Invalid,"reject out-of-order sample");
 check(f.ingest("soil-1",std::numeric_limits<double>::quiet_NaN(),0x30UL).status==Status::Invalid,"reject NaN");
 check(f.ingest("soil-1",std::numeric_limits<double>::infinity(),0x30UL).status==Status::Invalid,"reject infinity");
 check(f.ingest("unknown",50,0x30UL).status==Status::Invalid,"reject unknown device");
 Summary s=f.summary("soil-1");
 check(s.valid&&s.count==3&&s.alerts==2,"preserve aggregate counts");
 check(s.latest_timestamp_ms==0x20UL&&s.latest_value==50,"expose latest sample");
 check(s.window_count==3&&s.window_average==50&&s.window_minimum==18&&s.window_maximum==82,
       "calculate rolling window summary");
 check(!f.summary("missing").valid,"unknown summary invalid");
 for(int i=0;i<7;i++){char id[10];id[0]=static_cast<char>('a'+i);id[1]=0;check(f.register_device(id,0,100),"register within capacity");}
 check(!f.register_device("overflow",0,100),"enforce fixed device capacity");
 Fleet half_range;
 check(half_range.register_device("x",0,100),"register half-range test device");
 check(half_range.ingest("x",10,1).status==Status::Normal,"seed half-range timestamp");
 check(half_range.ingest("x",11,0x80000001UL).status==Status::Invalid,"reject ambiguous half-range delta");
 Fleet window;
 check(window.register_device("w",0,100),"register window test device");
 for(uint32_t i=1;i<=10;i++)check(window.ingest("w",static_cast<double>(i),i).status==Status::Normal,"accept rolling sample");
 Summary rolling=window.summary("w");
 check(rolling.window_count==8&&rolling.window_average==6.5&&rolling.window_minimum==3&&rolling.window_maximum==10,
       "rolling window evicts oldest sample at fixed capacity");
 if(failures)std::cerr<<failures<<" checks failed"<<std::endl;
 return failures?1:0;
}
