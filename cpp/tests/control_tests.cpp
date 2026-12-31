#include <cassert>
#include <cmath>
#include <limits>
#include <cstring>
#include "SensorFleet.h"
int main(){
 using namespace sensorfleet;Fleet f;
 assert(f.register_device("soil-1",20,80));assert(!f.register_device("soil-1",20,80));assert(!f.register_device("",20,80));assert(!f.register_device("bad",80,20));
 assert(f.ingest("soil-1",18,1).status==Status::Alert);assert(f.ingest("soil-1",82,2).status==Status::Alert);assert(f.ingest("soil-1",50,3).status==Status::Normal);
 assert(f.ingest("soil-1",50,3).status==Status::Invalid);assert(f.ingest("soil-1",std::numeric_limits<double>::quiet_NaN(),4).status==Status::Invalid);assert(f.ingest("unknown",50,4).status==Status::Invalid);
 Summary s=f.summary("soil-1");assert(s.valid&&s.count==3&&s.alerts==2&&fabs(s.average-50)<1e-9);assert(!f.summary("missing").valid);
 for(int i=0;i<7;i++){char id[10];id[0]='a'+i;id[1]=0;assert(f.register_device(id,0,100));}assert(!f.register_device("overflow",0,100));
 Fleet rollover;assert(rollover.register_device("node",0,100));assert(rollover.ingest("node",10,0xfffffff0UL).status==Status::Normal);assert(rollover.ingest("node",11,4U).status==Status::Normal);assert(rollover.ingest("node",12,4U).status==Status::Invalid);assert(rollover.ingest("node",12,3U).status==Status::Invalid);assert(rollover.summary("node").count==2);
 TelemetryQueue q;QueuedSample sample;assert(q.empty()&&!q.pop(sample));assert(!q.push("",1,1));assert(!q.push("x",std::numeric_limits<double>::infinity(),1));
 for(unsigned i=0;i<TelemetryQueue::CAPACITY;i++)assert(q.push("node",double(i),i));assert(q.size()==TelemetryQueue::CAPACITY);assert(!q.push("overflow",1,99)&&q.dropped()==1);
 for(unsigned i=0;i<TelemetryQueue::CAPACITY;i++){assert(q.pop(sample));assert(std::strcmp(sample.device_id,"node")==0);assert(sample.value==double(i)&&sample.timestamp==i);}
 assert(q.empty()&&!q.pop(sample));assert(q.push("wrap",42,100));assert(q.pop(sample)&&std::strcmp(sample.device_id,"wrap")==0&&sample.value==42);q.clear();assert(q.empty()&&q.dropped()==1);
}
