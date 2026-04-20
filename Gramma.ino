#include "senread.h"
void setup() {
   RobotSetup(); 
   Serial.begin(115200);
   SensorValue(207,256,190,247,163,204,197,225,145,183,184,205,240,242,183,106,894,912,899,911,794,910,899,913,676,906,904,908,913,911,866,350);
   TrackLineColor(0);
   // Setup บอร์ดหุ่นยนต์
   SW_A();      // รอจนกว่าจะกดปุ่ม SW_A
   delay(500);
  // CaliberateRobotSensor();
  // TrackTime(20, 0.014, 0.06, 1000);
  // Motor(0,0);

}

void loop() {
  Motor(0,0);
  // SerialSensor();
  // SerialPosition();
  // SerialCalibrateSensor();
  // PID(20, 0.015, 0.15);

}
