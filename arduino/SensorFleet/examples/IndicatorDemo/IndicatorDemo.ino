#include <Arduino.h>
#include <SensorFleet.h>
// Potentiometer simulates one sensor. An LED indicates out-of-range values.
// Pass raw millis() ticks: the core uses wrap-safe uint32_t sequence ordering.
#if defined(ARDUINO_ARCH_ESP32)
const int SENSOR_POT=34,ALERT_LED=18;
const double ADC_MAX=4095.0;
#else
const int SENSOR_POT=A0,ALERT_LED=8;
const double ADC_MAX=1023.0;
#endif
sensorfleet::Fleet fleet;
void setup(){
 Serial.begin(115200);pinMode(ALERT_LED,OUTPUT);digitalWrite(ALERT_LED,LOW);
 if(!fleet.register_device("soil-1",20,80))Serial.println("device registration failed");
}
void loop(){
 const double value=analogRead(SENSOR_POT)*100.0/ADC_MAX;
 const uint32_t timestamp_ms=millis();
 const sensorfleet::Result r=fleet.ingest("soil-1",value,timestamp_ms);
 digitalWrite(ALERT_LED,r.status==sensorfleet::Status::Alert?HIGH:LOW);
 const sensorfleet::Summary s=fleet.summary("soil-1");
 Serial.print("value=");Serial.print(value);
 Serial.print(" readings=");Serial.print(s.count);
 Serial.print(" alerts=");Serial.print(s.alerts);
 Serial.print(" window_avg=");Serial.print(s.window_average);
 Serial.print(" window_min=");Serial.print(s.window_minimum);
 Serial.print(" window_max=");Serial.println(s.window_maximum);
 delay(1000);
}
