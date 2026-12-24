#ifndef LORD_SUMI_SENSOR_FLEET_H
#define LORD_SUMI_SENSOR_FLEET_H
#include <math.h>
#include <stdint.h>
#include <string.h>
namespace sensorfleet {
enum class Status { Invalid, Normal, Alert };
struct Result {Status status;double value;Result(Status s,double v):status(s),value(v){}};
struct Summary {
 bool valid;uint32_t count,alerts;double average;
 Summary(bool v,uint32_t n,uint32_t a,double avg):valid(v),count(n),alerts(a),average(avg){}
};
class Fleet {
 public:
 static const int MAX_DEVICES=8;
 static const int ID_LENGTH=16;
 Fleet():used_(0){}
 bool register_device(const char* id,double minimum,double maximum){
  if(!id||!id[0]||strlen(id)>=ID_LENGTH||!isfinite(minimum)||!isfinite(maximum)||
     minimum>=maximum||used_>=MAX_DEVICES||find(id)>=0)return false;
  Device& d=devices_[used_++];
  strncpy(d.id,id,ID_LENGTH);d.id[ID_LENGTH-1]='\0';
  d.minimum=minimum;d.maximum=maximum;d.count=0;d.alerts=0;d.sum=0;
  d.last_timestamp=0;d.has_last=false;
  return true;
 }
 Result ingest(const char* id,double value,uint32_t timestamp){
  int index=find(id);
  if(index<0||!isfinite(value))return Result(Status::Invalid,value);
  Device& d=devices_[index];
  if((d.has_last&&timestamp<=d.last_timestamp)||d.count==UINT32_MAX||
     !isfinite(d.sum+value))return Result(Status::Invalid,value);
  Status status=value<d.minimum||value>d.maximum?Status::Alert:Status::Normal;
  d.count++;
  if(status==Status::Alert)d.alerts++;
  d.sum+=value;d.last_timestamp=timestamp;d.has_last=true;
  return Result(status,value);
 }
 Summary summary(const char* id)const{
  int index=find(id);
  if(index<0)return Summary(false,0,0,0);
  const Device& d=devices_[index];
  return Summary(true,d.count,d.alerts,d.count?d.sum/d.count:0);
 }
 private:
 struct Device {char id[ID_LENGTH];double minimum,maximum,sum;uint32_t count,alerts,last_timestamp;bool has_last;};
 Device devices_[MAX_DEVICES];int used_;
 int find(const char* id)const{
  if(!id)return -1;
  for(int i=0;i<used_;i++)if(strcmp(devices_[i].id,id)==0)return i;
  return -1;
 }
};
// Single-producer/single-consumer style FIFO. Calls must be serialized by the
// application; this class deliberately provides no ISR/thread synchronization.
struct QueuedSample {
 char device_id[Fleet::ID_LENGTH]; double value; uint32_t timestamp;
};
class TelemetryQueue {
 public:
 static const uint8_t CAPACITY=16;
 TelemetryQueue():head_(0),tail_(0),size_(0),dropped_(0){}
 bool push(const char* id,double value,uint32_t timestamp){
  if(!id||!id[0]||strlen(id)>=Fleet::ID_LENGTH||!isfinite(value))return false;
  if(size_==CAPACITY){if(dropped_!=UINT32_MAX)++dropped_;return false;}
  QueuedSample& slot=items_[tail_];
  strncpy(slot.device_id,id,Fleet::ID_LENGTH);slot.device_id[Fleet::ID_LENGTH-1]='\0';
  slot.value=value;slot.timestamp=timestamp;
  tail_=static_cast<uint8_t>((tail_+1U)%CAPACITY);++size_;
  return true;
 }
 bool pop(QueuedSample& out){
  if(size_==0)return false;
  out=items_[head_];head_=static_cast<uint8_t>((head_+1U)%CAPACITY);--size_;
  return true;
 }
 uint8_t size()const{return size_;}
 bool empty()const{return size_==0;}
 uint32_t dropped()const{return dropped_;}
 void clear(){head_=tail_=size_=0;}
 private:
 QueuedSample items_[CAPACITY];uint8_t head_,tail_,size_;uint32_t dropped_;
};
}
#endif
