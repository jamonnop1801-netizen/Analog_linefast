#include "senread.h"
void setup() {
   RobotSetup(); 
   Serial.begin(115200);
   SensorValue(194,234,169,214,146,193,182,209,132,161,171,178,225,213,163,101,910,919,912,918,879,917,909,919,701,913,913,915,921,919,912,526);
   TrackLineColor(1);
   // Setup บอร์ดหุ่นยนต์
   SW_A();      // รอจนกว่าจะกดปุ่ม SW_A
   delay(500);
  // CaliberateRobotSensor();
  // TrackTime10(20, 0.020, 0.06, 200);
  // TrackTime10(30, 0.020, 0.06, 200);
  // TrackTime10(40, 0.020, 0.06, 200);

  // TrackTime10(35, 0.025, 0.06, 10000);

  // Motor(0,0);

}

void loop() {
  // Motor(0,0);
  // SerialSensor();
  // SerialPosition();
  PID12(20,0.028,0.08);
  // SerialCalibrateSensor();
  // PID(20, 0.015, 0.15);

}
