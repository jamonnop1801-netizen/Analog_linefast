#include <light_CD74HC4067.h>
#include <SPACE_S.h>
#define NUM_SENSORS 16        // กำหนดจำนวนเซนเซอร์ทั้งหมดว่ามี 16 ตัว
#define REF 450

// กำหนดขาเลือกช่องของ MUX (S0 - S3) เป็น A6, A3, A2, A1
CD74HC4067 my_mux(A4, A3, A2, A1);
const int signal_pin = A0;; // ขาที่เชื่อมสัญญาณจาก MUX ไปยัง Arduino

// ตัวแปรสำหรับเก็บค่าแอนะล็อกจากเซ็นเซอร์
int LastError;                     // เก็บค่าความเบี่ยงเบน (Error) ของลูปที่แล้ว เพื่อใช้ในสูตร PD (Derivative)
int MinValue[NUM_SENSORS];         // อาร์เรย์เก็บค่าแสงต่ำสุดของเซนเซอร์แต่ละตัว (ได้ตอน Calibrate)
int MaxValue[NUM_SENSORS];         // อาร์เรย์เก็บค่าแสงสูงสุดของเซนเซอร์แต่ละตัว (ได้ตอน Calibrate)
uint8_t F_PIN[NUM_SENSORS] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 }; // กำหนดช่อง (Channel) ของ Multiplexer
uint16_t F[NUM_SENSORS];           // อาร์เรย์หลักสำหรับเก็บค่าแสงที่อ่านได้และผ่านการแปลงค่าแล้ว
uint16_t sensorValues[NUM_SENSORS];

int LineColor = 0;  
// ฟังก์ชันสำหรับกำหนดสีเส้นที่จะวิ่งตาม
void TrackLineColor(int Col) {
  LineColor = Col;
}

int analog16(int channel) {
  my_mux.channel(channel);         // สั่ง Multiplexer สลับไปช่องที่ต้องการ
  int val = analogRead(signal_pin);// อ่านค่าอนาล็อกจากพิน A0
  return val;                      // ส่งค่าที่อ่านได้กลับไป
}

void Read() {
  for (int _sensor = 0; _sensor < NUM_SENSORS; _sensor++) {
    F[_sensor] = analog16(F_PIN[_sensor]); // อ่านค่ามาเก็บไว้ในอาร์เรย์ F
  }
}

void ReadCalibrate() {
  if(LineColor == 0){ // กรณีวิ่งตาม "เส้นสีดำ"
    Read();           // อ่านค่าดิบ
    for (int i = 0; i < NUM_SENSORS; i++) {
      unsigned int calmin, calmax;
      long x = 0;
      calmin = MinValue[i]; // ดึงค่าต่ำสุดที่เคย Calibrate ไว้
      calmax = MaxValue[i]; // ดึงค่าสูงสุดที่เคย Calibrate ไว้
      // แปลงค่าดิบจากช่วง [calmin - calmax] ให้อยู่ในช่วง [0 - 1000]
      x = map(F[i], calmin, calmax, 0, 1000); 
      if (x < 0) x = 0;       // ป้องกันค่าหลุดขอบล่าง (Clamp)
      if (x > 1000) x = 1000; // ป้องกันค่าหลุดขอบบน (Clamp)
      F[i] = x;               // อัปเดตค่าที่แปลงแล้วกลับลงไปในอาร์เรย์
    }
  } else { // กรณีวิ่งตาม "เส้นสีขาว"
    Read();
    for (int i = 0; i < NUM_SENSORS; i++) {
      unsigned int calmin, calmax;
      int x = 0;
      calmin = MinValue[i];
      calmax = MaxValue[i];
      // แปลงค่าและสลับฝั่ง (Invert) ให้อยู่ในช่วง [800 - 0]
      x = map(F[i], calmin, calmax, 800, 0); 
      if (x < 0) x = 0;
      if (x > 800) x = 800;
      F[i] = x;
    }
  }
}

// ฟังก์ชันกวาดหาค่าต่ำสุด-สูงสุดของแสงในสนาม (Calibrate)
void CalibrateSensor(int pauseTime, int samples) {
  // รีเซ็ตค่าเริ่มต้นก่อนเริ่มเก็บข้อมูล
  for (int i = 0; i < NUM_SENSORS; i++) {
    MinValue[i] = 1000; // เซ็ต Min ไว้สูงๆ เพื่อให้ถูกแทนที่ได้ง่าย
    MaxValue[i] = 0;    // เซ็ต Max ไว้ต่ำๆ
  }
  // วนเก็บข้อมูลตามจำนวนรอบ (samples) ที่กำหนด
  for (int startSamp = 0; startSamp <= samples; startSamp++) {
    Read();
    for (int i = 0; i < NUM_SENSORS; i++) {
      // เทียบหาค่าที่น้อยที่สุดและมากที่สุดของแต่ละเซนเซอร์
      MinValue[i] = (F[i] <= MinValue[i] ? F[i] : MinValue[i]);
      MaxValue[i] = (F[i] >= MaxValue[i] ? F[i] : MaxValue[i]);
    }
    delay(pauseTime); // หน่วงเวลาระหว่างเก็บข้อมูลแต่ละรอบ
  }
  // ปรับชดเชยค่า (Margin) กันเหนียว
  for (int i = 0; i < NUM_SENSORS; i++) {
    MinValue[i] += 50; 
    MaxValue[i] -= 40; 
  }
}

// ฟังก์ชันสั่งรันการ Calibrate ก่อนเริ่มใช้งานจริง (สื่อสารผ่าน Serial Monitor)
void CaliberateRobotSensor() {
  Serial.println("Press OK to start caribrate Front Sensor");
  SW_B(); // รอให้ผู้ใช้กดปุ่ม OK บนบอร์ด
  Serial.println("Caribrating");
  delay(500); // ส่งเสียงเตือน
  CalibrateSensor(20, 200); // สั่งกวาดค่าเซนเซอร์ 200 รอบ
   delay(500); // ส่งเสียงเตือนเสร็จสิ้น
  Serial.println("Finish");
  
  // ปริ้นท์โค้ดออกมาให้เราก๊อปปี้ไปวางในโค้ดหลักได้เลย (Hardcode ค่า Min/Max)
  Serial.print("SensorValue (");
  for (int i = 0; i < NUM_SENSORS; i++) { // ปริ้นท์ค่า Min
    Serial.print(MinValue[i]);
    if (i < NUM_SENSORS - 1) Serial.print(",");
    else Serial.print(",");
  }
  for (int i = 0; i < NUM_SENSORS; i++) { // ปริ้นท์ค่า Max
    Serial.print(MaxValue[i]);
    if (i < NUM_SENSORS - 1) Serial.print(",");
    else Serial.println(");");
  }
  while (1); // ค้างโปรแกรมไว้ตรงนี้ (ไม่ให้หุ่นวิ่งต่อ)
}

// ฟังก์ชันสำหรับรับค่า Calibrate แบบกำหนดเอง (Hardcode) ใส่เข้าไปตรงๆ
// ฟังก์ชันสำหรับรับค่า Calibrate แบบกำหนดเอง (Hardcode)
void SensorValue(
  uint16_t minF0, uint16_t minF1, uint16_t minF2, uint16_t minF3, 
  uint16_t minF4, uint16_t minF5, uint16_t minF6, uint16_t minF7, 
  uint16_t minF8, uint16_t minF9, uint16_t minF10, uint16_t minF11, 
  uint16_t minF12, uint16_t minF13, uint16_t minF14, uint16_t minF15,
  
  uint16_t maxF0, uint16_t maxF1, uint16_t maxF2, uint16_t maxF3, 
  uint16_t maxF4, uint16_t maxF5, uint16_t maxF6, uint16_t maxF7, 
  uint16_t maxF8, uint16_t maxF9, uint16_t maxF10, uint16_t maxF11, 
  uint16_t maxF12, uint16_t maxF13, uint16_t maxF14, uint16_t maxF15
) {
  // บันทึกค่า Min ลง Array
  MinValue[0] = minF0;   MinValue[1] = minF1;   MinValue[2] = minF2;   MinValue[3] = minF3;
  MinValue[4] = minF4;   MinValue[5] = minF5;   MinValue[6] = minF6;   MinValue[7] = minF7;
  MinValue[8] = minF8;   MinValue[9] = minF9;   MinValue[10] = minF10; MinValue[11] = minF11;
  MinValue[12] = minF12; MinValue[13] = minF13; MinValue[14] = minF14; MinValue[15] = minF15;

  // บันทึกค่า Max ลง Array
  MaxValue[0] = maxF0;   MaxValue[1] = maxF1;   MaxValue[2] = maxF2;   MaxValue[3] = maxF3;
  MaxValue[4] = maxF4;   MaxValue[5] = maxF5;   MaxValue[6] = maxF6;   MaxValue[7] = maxF7;
  MaxValue[8] = maxF8;   MaxValue[9] = maxF9;   MaxValue[10] = maxF10; MaxValue[11] = maxF11;
  MaxValue[12] = maxF12; MaxValue[13] = maxF13; MaxValue[14] = maxF14; MaxValue[15] = maxF15;
}

// ฟังก์ชันคำนวณว่าเส้นอยู่ตำแหน่งไหนใต้เซนเซอร์ (อ่านครบ 16 ตัว)
int readPosition(int Track, int noise) {
  unsigned char i, online = 0;
  unsigned long avg = 0;
  unsigned int sum = 0;
  static int last_value = 0; // จำค่าตำแหน่งล่าสุดไว้กรณีหลุดเส้น
  
  ReadCalibrate(); // อ่านและแปลงค่าเซนเซอร์ก่อน
  
  for (i = 0; i < NUM_SENSORS; i++) {
    int values = F[i];
    if (values > Track) { // ถ้าค่าแสงเกินจุด Track ถือว่า "เจอเส้น"
      online = 1;
    }
    if (values > noise) { // เอาเฉพาะค่าที่เกินจุด Noise มาคำนวณ
      avg += (long)(values) * (i * 1000); // ค่าน้ำหนักตามตำแหน่ง (ตัวที่ 0, 1000, 2000...15000)
      sum += values; // ผลรวมค่าเซนเซอร์
    }
  }
  
  if (!online) { // กรณี "หลุดเส้น" (ไม่เจอเซนเซอร์ตัวไหนเห็นเส้นเลย)
    // ตรวจสอบว่าก่อนหลุด เส้นอยู่ฝั่งซ้ายหรือขวา
    if (last_value < (NUM_SENSORS - 1) * 1000 / 2) {
      return 0; // หลุดทางซ้าย คืนค่าสุดขอบซ้าย
    } else {
      return (NUM_SENSORS - 1) * 1000; // หลุดทางขวา คืนค่าสุดขอบขวา
    }
  }
  
  last_value = avg / sum; // สูตร Center of Mass (ได้ตำแหน่งประมาณ 0 ถึง 15000)
  return last_value;
}

// อ่านตำแหน่งจากเซนเซอร์ 6 ตัวกลาง (F[5] ถึง F[10])
int readPosition6(int Track, int noise) {
  unsigned char i, online = 0;
  unsigned long avg = 0;
  unsigned int sum = 0;
  static int last_value = 0;
  
  ReadCalibrate();
  for (i = 0; i < 6; i++) {
    int values = F[i + 5]; // ขยับจุดเริ่มไปที่ F[5]
    if (values > Track) online = 1;
    if (values > noise) {
      avg += (long)(values) * (i * 1000);
      sum += values;
    }
  }
  if (!online) {
    if (last_value < 2500) return 0; // หลุดซ้าย
    else return 5000;              // หลุดขวา
  }
  last_value = avg / sum;
  return last_value; // คืนค่า 0 - 5000 (กึ่งกลางคือ 2500)
}

// อ่านตำแหน่งจากเซนเซอร์ 8 ตัวกลาง (F[4] ถึง F[11])
int readPosition8(int Track, int noise) {
  unsigned char i, online = 0;
  unsigned long avg = 0;
  unsigned int sum = 0;
  static int last_value = 0;
  
  ReadCalibrate();
  for (i = 0; i < 8; i++) {
    int values = F[i + 4]; // ขยับจุดเริ่มไปที่ F[4]
    if (values > Track) online = 1;
    if (values > noise) {
      avg += (long)(values) * (i * 1000);
      sum += values;
    }
  }
  if (!online) {
    if (last_value < 3500) return 0;
    else return 7000;
  }
  last_value = avg / sum;
  return last_value; // คืนค่า 0 - 7000 (กึ่งกลางคือ 3500)
}

// อ่านตำแหน่งจากเซนเซอร์ 10 ตัวกลาง (F[3] ถึง F[12])
int readPosition10(int Track, int noise) {
  unsigned char i, online = 0;
  unsigned long avg = 0;
  unsigned int sum = 0;
  static int last_value = 0;
  
  ReadCalibrate();
  for (i = 0; i < 10; i++) {
    int values = F[i + 3]; // ขยับจุดเริ่มไปที่ F[3]
    if (values > Track) online = 1;
    if (values > noise) {
      avg += (long)(values) * (i * 1000);
      sum += values;
    }
  }
  if (!online) {
    if (last_value < 4500) return 0;
    else return 9000;
  }
  last_value = avg / sum;
  return last_value; // คืนค่า 0 - 9000 (กึ่งกลางคือ 4500)
}

int readPosition12(int Track, int noise) {
  unsigned char i, online = 0;
  unsigned long avg = 0;
  unsigned int sum = 0;
  static int last_value = 0;
  
  ReadCalibrate();
  for (i = 0; i < 12; i++) {
    int values = F[i + 2]; // ขยับจุดเริ่มไปที่ F[3]
    if (values > Track) online = 1;
    if (values > noise) {
      avg += (long)(values) * (i * 1000);
      sum += values;
    }
  }
  if (!online) {
    if (last_value < 6000) return 0;
    else return 12000;
  }
  last_value = avg / sum;
  return last_value; // คืนค่า 0 - 9000 (กึ่งกลางคือ 4500)
}


int readPosition_DashLine(int Track, int noise) {
  unsigned char i, online = 0;
  unsigned long avg = 0;
  unsigned int sum = 0;
  static int last_value = 0;
  
  ReadCalibrate();
  
  for (i = 0; i < NUM_SENSORS; i++) {
    int values = F[i];
    if (values > Track) {
      online = 1;
    }
    if (values > noise) {
      avg += (long)(values) * (i * 1000);
      sum += values;
    }
  }
  
  if (!online) { 
    // กรณีหลุดเส้นประ ไม่ว่าจะหลุดไปทางไหน ให้คืนค่าเป็น "จุดกึ่งกลาง (7500)" เสมอ
    // เพื่อให้หุ่นวิ่งตรงไปข้างหน้าจนกว่าจะเจอเส้นประท่อนต่อไป
    return (NUM_SENSORS - 1) * 1000 / 2; // 15000 / 2 = 7500
  }
  
  last_value = avg / sum;
  return last_value;
}

// วิ่งตามเส้นด้วยสมการ PD (Proportional-Derivative) อ่านเต็ม 16 เซนเซอร์
void PID(int Speed, float Kp, float Kd) {
  int Pos = readPosition(250, 50); // หาตำแหน่งเส้น
  int Error = Pos - 7500;          // หาความเบี่ยงเบนจากจุดกึ่งกลาง (เซนเซอร์มี 16 ตัว จุดกึ่งกลางคือ 7500)
  
  // สมการควบคุม PD
  int PID_Value = (Kp * Error) + (Kd * (Error - LastError)); 
  LastError = Error; // จำ Error ไว้ใช้คำนวณค่า Derivative ในรอบต่อไป
  
  // ปรับกำลังมอเตอร์
  int LeftPower = Speed + PID_Value; 
  int RightPower = Speed - PID_Value;
  
  // จำกัดความเร็วสูงสุดและต่ำสุดของมอเตอร์ซ้าย
  if (LeftPower > 100) LeftPower = 100;
  if (LeftPower < 0) LeftPower = -25; // ยอมให้มอเตอร์หมุนถอยหลังนิดหน่อย (-25) เพื่อเลี้ยวให้วงแคบขึ้น
  
  // จำกัดความเร็วสูงสุดและต่ำสุดของมอเตอร์ขวา
  if (RightPower > 100) RightPower = 100;
  if (RightPower < 0) RightPower = -25;
  
  Motor(LeftPower, RightPower); // สั่งมอเตอร์หมุน
}

void PID6(int Speed, float Kp, float Kd) {
  int Pos = readPosition6(250, 50); 
  int Error = Pos - 2500;          
  
  int PID_Value = (Kp * Error) + (Kd * (Error - LastError)); 
  LastError = Error; 
  
  int LeftPower = Speed + PID_Value; 
  int RightPower = Speed - PID_Value;
  
  if (LeftPower > 100) LeftPower = 100;
  if (LeftPower < 0) LeftPower = -25; 
  if (RightPower > 100) RightPower = 100;
  if (RightPower < 0) RightPower = -25;
  
  Motor(LeftPower, RightPower); 
}

// PID สำหรับ 8 เซนเซอร์ (กึ่งกลางคือ 3500)
void PID8(int Speed, float Kp, float Kd) {
  int Pos = readPosition8(250, 50); 
  int Error = Pos - 3500;          
  
  int PID_Value = (Kp * Error) + (Kd * (Error - LastError)); 
  LastError = Error; 
  
  int LeftPower = Speed + PID_Value; 
  int RightPower = Speed - PID_Value;
  
  if (LeftPower > 100) LeftPower = 100;
  if (LeftPower < 0) LeftPower = -25; 
  if (RightPower > 100) RightPower = 100;
  if (RightPower < 0) RightPower = -25;
  
  Motor(LeftPower, RightPower); 
}

// PID สำหรับ 10 เซนเซอร์ (กึ่งกลางคือ 4500)
void PID10(int Speed, float Kp, float Kd) {
  int Pos = readPosition10(250, 50); 
  int Error = Pos - 4500;   

  if (abs(Error)==4500 ){
    Error = 0;
  }

  // Serial.println(Error);
  int PID_Value = (Kp * Error) + (Kd * (Error - LastError)); 
  LastError = Error; 
  
  int LeftPower = Speed + PID_Value; 
  int RightPower = Speed - PID_Value;
  
  if (LeftPower > 100) LeftPower = 100;
  if (LeftPower < 0) LeftPower = -25; 
  if (RightPower > 100) RightPower = 100;
  if (RightPower < 0) RightPower = -25;
  
  Motor(LeftPower, RightPower); 
}

void PID12(int Speed, float Kp, float Kd) {
  int Pos = readPosition12(250, 50); 
  int Error = Pos - 5500;   

  if (abs(Error)>=3500 ){
    Error = 0;
  }

  // Serial.println(Error);
  int PID_Value = (Kp * Error) + (Kd * (Error - LastError)); 
  LastError = Error; 
  
  int LeftPower = Speed + PID_Value; 
  int RightPower = Speed - PID_Value;
  
  if (LeftPower > 100) LeftPower = 100;
  if (LeftPower < 0) LeftPower = -25; 
  if (RightPower > 100) RightPower = 100;
  if (RightPower < 0) RightPower = -25;
  
  Motor(LeftPower, RightPower); 
}

// PID สำหรับวิ่งเส้นประ (อ่าน 16 เซนเซอร์ แต่ใช้ฟังก์ชัน DashLine ที่หลุดเส้นแล้ววิ่งตรง)
void PID_DashLine(int Speed, float Kp, float Kd) {
  int Pos = readPosition_DashLine(250, 50); 
  int Error = Pos - 7500; // 16 เซนเซอร์ กึ่งกลางคือ 7500 เท่าเดิม
  
  int PID_Value = (Kp * Error) + (Kd * (Error - LastError)); 
  LastError = Error; 
  
  int LeftPower = Speed + PID_Value; 
  int RightPower = Speed - PID_Value;
  
  if (LeftPower > 100) LeftPower = 100;
  if (LeftPower < 0) LeftPower = -25; 
  if (RightPower > 100) RightPower = 100;
  if (RightPower < 0) RightPower = -25;
  
  Motor(LeftPower, RightPower); 
}

void TrackTime(int Speed, float Kp, float Kd, int TotalTime) {
  unsigned long StartTime = millis();          // บันทึกเวลาเริ่มต้น
  unsigned long EndTime = StartTime + TotalTime; // คำนวณเวลาเป้าหมาย
  while (millis() <= EndTime) {                // ตราบใดที่เวลายังไม่ถึงเป้าหมาย
    PID(Speed, Kp, Kd);                        // ให้วิ่งตามเส้นต่อไปเรื่อยๆ
  }
}

void TrackTime6(int Speed, float Kp, float Kd, int TotalTime) {
  unsigned long StartTime = millis();          // บันทึกเวลาเริ่มต้น
  unsigned long EndTime = StartTime + TotalTime; // คำนวณเวลาเป้าหมาย
  while (millis() <= EndTime) {                // ตราบใดที่เวลายังไม่ถึงเป้าหมาย
    PID6(Speed, Kp, Kd);                        // ให้วิ่งตามเส้นต่อไปเรื่อยๆ
  }
}

void TrackTime8(int Speed, float Kp, float Kd, int TotalTime) {
  unsigned long StartTime = millis();          // บันทึกเวลาเริ่มต้น
  unsigned long EndTime = StartTime + TotalTime; // คำนวณเวลาเป้าหมาย
  while (millis() <= EndTime) {                // ตราบใดที่เวลายังไม่ถึงเป้าหมาย
    PID8(Speed, Kp, Kd);                        // ให้วิ่งตามเส้นต่อไปเรื่อยๆ
  }
}

void TrackTime10(int Speed, float Kp, float Kd, int TotalTime) {
  unsigned long StartTime = millis();          // บันทึกเวลาเริ่มต้น
  unsigned long EndTime = StartTime + TotalTime; // คำนวณเวลาเป้าหมาย
  while (millis() <= EndTime) {                // ตราบใดที่เวลายังไม่ถึงเป้าหมาย
    PID10(Speed, Kp, Kd);                        // ให้วิ่งตามเส้นต่อไปเรื่อยๆ
  }
}

void SerialSensor() {
  while (1) {
    Read();
    for (int _serialF = 0; _serialF < NUM_SENSORS; _serialF++) {
      Serial.print(F[_serialF]); Serial.print("\t");
    }
    Serial.println(""); delay(50);
  }
}

void SerialPosition() {
  while (1) {
    int Pos = readPosition(250, 50);
    int Error_F = Pos - 7500;
    Serial.print("Pos = "); Serial.print(Pos);
    Serial.print("                  Error = "); Serial.println(Error_F);
    delay(50);
  }
}

// ดูค่าแสงแบบที่ Calibrate (Map เป็น 0-1000) เรียบร้อยแล้ว
void SerialCalibrateSensor() {
  while (1) {
    ReadCalibrate();
    for (int _serialF = 0; _serialF < NUM_SENSORS; _serialF++) {
      Serial.print(F[_serialF]); Serial.print("\t");
    }
    Serial.println(""); delay(100);
  }
}
