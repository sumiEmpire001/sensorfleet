#ifndef LORD_SUMI_SENSOR_FLEET_H
#define LORD_SUMI_SENSOR_FLEET_H
#include <math.h>
#include <stdint.h>
#include <string.h>
namespace sensorfleet {
enum class Status { Invalid, Normal, Alert };
struct Result { Status status; double value; Result(Status s,double v):status(s),value(v){} };
struct Summary {
 bool valid; uint32_t count,alerts; double average;
 uint32_t latest_timestamp_ms; double latest_value;
 uint8_t window_count; double window_average,window_minimum,window_maximum;
 Summary(bool v,uint32_t n,uint32_t a,double avg,uint32_t ts,double latest,
         uint8_t wc,double wa,double wmin,double wmax)
  :valid(v),count(n),alerts(a),average(avg),latest_timestamp_ms(ts),latest_value(latest),
   window_count(wc),window_average(wa),window_minimum(wmin),window_maximum(wmax){}
};
class Fleet {
 public:
 static const int MAX_DEVICES=8;
 static const int ID_LENGTH=16;
 static const uint8_t WINDOW_SIZE=8;
 Fleet():used_(0){}
 bool register_device(const char* id,double minimum,double maximum){
  if(!id||!id[0]||strlen(id)>=ID_LENGTH||!isfinite(minimum)||!isfinite(maximum)||
     minimum>=maximum||used_>=MAX_DEVICES||find(id)>=0)return false;
  Device& d=devices_[used_++];
  strncpy(d.id,id,ID_LENGTH);d.id[ID_LENGTH-1]='\\0';
  d.minimum=minimum;d.maximum=maximum;d.count=0;d.alerts=0;d.sum=0;
  d.last_timestamp_ms=0;d.has_last=false;d.latest_value=0;d.window_sum=0;
  d.window_count=0;d.window_next=0;
  for(uint8_t i=0;i<WINDOW_SIZE;i++)d.window[i]=0;
  return true;
 }
 Result ingest(const char* id,double value,uint32_t timestamp_ms){
  int index=find(id);
  if(index<0||!isfinite(value))return Result(Status::Invalid,value);
  Device& d=devices_[index];
  if((d.has_last&&!is_newer(timestamp_ms,d.last_timestamp_ms))||d.count==UINT32_MAX||
     !isfinite(d.sum+value))return Result(Status::Invalid,value);
  const double old_value=d.window_count==WINDOW_SIZE?d.window[d.window_next]:0.0;
  const double next_window_sum=d.window_sum-old_value+value;
  if(!isfinite(next_window_sum))return Result(Status::Invalid,value);
  const Status status=value<d.minimum||value>d.maximum?Status::Alert:Status::Normal;
  d.count++;
  if(status==Status::Alert)d.alerts++;
  d.sum+=value;d.window_sum=next_window_sum;d.latest_value=value;
  d.window[d.window_next]=value;
  d.window_next=static_cast<uint8_t>((d.window_next+1U)%WINDOW_SIZE);
  if(d.window_count<WINDOW_SIZE)d.window_count++;
  d.last_timestamp_ms=timestamp_ms;d.has_last=true;
  return Result(status,value);
 }
 Summary summary(const char* id)const{
  int index=find(id);
  if(index<0)return Summary(false,0,0,0,0,0,0,0,0,0);
  const Device& d=devices_[index];
  double minimum=0,maximum=0;
  if(d.window_count){
   minimum=d.window[0];maximum=d.window[0];
   for(uint8_t i=1;i<d.window_count;i++){
    if(d.window[i]<minimum)minimum=d.window[i];
    if(d.window[i]>maximum)maximum=d.window[i];
   }
  }
  return Summary(true,d.count,d.alerts,d.count?d.sum/d.count:0,
                 d.last_timestamp_ms,d.latest_value,d.window_count,
                 d.window_count?d.window_sum/d.window_count:0,minimum,maximum);
 }
 private:
 struct Device {
  char id[ID_LENGTH];double minimum,maximum,sum,latest_value,window_sum;
  double window[WINDOW_SIZE];uint32_t count,alerts,last_timestamp_ms;
  uint8_t window_count,window_next;bool has_last;
 };
 Device devices_[MAX_DEVICES];int used_;
 static bool is_newer(uint32_t candidate,uint32_t previous){
  const uint32_t delta=candidate-previous;
  return delta!=0U&&delta<0x80000000UL;
 }
 int find(const char* id)const{
  if(!id)return -1;
  for(int i=0;i<used_;i++)if(strcmp(devices_[i].id,id)==0)return i;
  return -1;
 }
};
}
#endif
