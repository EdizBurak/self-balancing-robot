#include <Wire.h>
#include <SoftwareSerial.h>

// --- Bluetooth Pinleri ---
SoftwareSerial BTSerial(2, 3); // RX, TX (HC-05)

// --- Motor Sürücü Pinleri (L298N) ---
#define ENA 10 // Sol Motor Hız (PWM)
#define IN1 6 // Sol Motor İleri
#define IN2 7 // Sol Motor Geri
#define IN3 8 // Sağ Motor İleri
#define IN4 9 // Sağ Motor Geri
#define ENB 11 // Sağ Motor Hız (PWM)

// --- MPU6050 Değişkenleri ---
const int MPU_ADDR = 0x68;
float AccY, AccZ;
float GyroX;
float accAngle, gyroRate, currentAngle;
unsigned long previousTime, currentTime;
float elapsedTime;

// --- GÜÇ VE ÖLÜ BÖLGE (DEADBAND) AYARLARI ---
// Motorların mekanik sürtünmesini yenmesi için gereken minimum güç.
// Eskiden 20'ydi, motorların ileri yönde zorlanma ihtimaline karşı 50 yapıldı.
const int MIN_PWM = 50;

// --- PID Katsayıları ---
// Not: Robotun tam dengede durması için bu değerleri kendi şasenize göre ince ayarlamanız gerekecektir.
float Kp = 25.0;
float Ki = 0.2;
float Kd = 1.5;
float setPoint = 0.0; // Robotun dengede durması gereken açı (Dik konum)
float error = 0, previousError = 0;
float pidP = 0, pidI = 0, pidD = 0, pidOutput = 0;
int turnOffset = 0; // Sağa/sola dönüş için motorlar arası hız farkı

void setup() {
  Serial.begin(9600);
  BTSerial.begin(9600);
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);
  // MPU6050 Başlatma
  Wire.begin();
  Wire.setWireTimeout(3000, true);
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0x00);
  Wire.endTransmission(true);
  // --- ANLIK TEPKİYİ ÖNLEYEN GECİKME ---
  Serial.println("Sistem Baslatiliyor... Lutfen robotu 3 saniye boyunca dik tutun!");
  delay(3000); // Sensörün oturması ve robotu dikleştirmeniz için 3 saniye bekleme
  previousTime = millis(); // Zamanlayıcıyı tam motorlar başlamadan hemen önce sıfırla
  Serial.println("Motorlar Aktif!");
}

void loop() {
  int leftMotorSpeed, rightMotorSpeed;
  // Bluetooth komutlarını dinleme
  if (BTSerial.available()) {
    char cmd = BTSerial.read();
    handleBluetoothCommand(cmd);
  }
  // Zaman hesaplaması
  currentTime = millis();
  elapsedTime = (currentTime - previousTime) / 1000.0;
  previousTime = currentTime;
  // İvmeölçer verilerini okuma
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 6, true);
  Wire.read(); Wire.read(); // X eksenini atla
  AccY = (Wire.read() << 8 | Wire.read()) / 16384.0;
  AccZ = (Wire.read() << 8 | Wire.read()) / 16384.0;
  // Jiroskop verilerini okuma
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x43);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 2, true);
  GyroX = (Wire.read() << 8 | Wire.read()) / 131.0;
  // Açı hesaplaması (Tamamlayıcı Filtre - Complementary Filter)
  accAngle = atan2(AccY, AccZ) * 180 / PI;
  gyroRate = GyroX;
  currentAngle = 0.98 * (currentAngle + gyroRate * elapsedTime) + 0.02 * accAngle;
  // PID Hata hesaplaması
  error = currentAngle - setPoint;
  // --- UFAK HATA SUSTURUCUSU ---
  if (abs(error) < 0.3) {
    pidOutput = 0;
    pidI = 0; // Motorlar durduğunda Integral birikmesini sıfırla
  } else {
    pidP = Kp * error;
    pidI = pidI + (Ki * error * elapsedTime);
    // Integral birikmesini (Wind-up) önlemek için donanım sınırına (255) ayarlandı
    if(pidI > 255) pidI = 255;
    if(pidI < -255) pidI = -255;
    pidD = Kd * ((error - previousError) / elapsedTime);
    pidOutput = pidP + pidI + pidD;
    if (pidOutput>155) pidOutput=155;
    if (pidOutput<-155) pidOutput=-155;
    pidI=pidOutput-pidP-pidD;
  }
  previousError = error;
  // Güvenlik: Açı 40 dereceyi geçerse robot düşmüş demektir, motorları durdur.
  if (abs(currentAngle) > 40) {
    motorControl(0, 0);
    pidI = 0;
  } else {
    leftMotorSpeed = pidOutput;
    rightMotorSpeed = pidOutput;
    // Ölü bölge (Deadband) uygulaması - Motorların harekete geçme eşiği
    if (leftMotorSpeed > 0) leftMotorSpeed += MIN_PWM;
    else if (leftMotorSpeed < 0) leftMotorSpeed -= MIN_PWM;
    if (rightMotorSpeed > 0) rightMotorSpeed += MIN_PWM;
    else if (rightMotorSpeed < 0) rightMotorSpeed -= MIN_PWM;
    // Bluetooth dönüş komutlarını ekle
    leftMotorSpeed += turnOffset;
    rightMotorSpeed -= turnOffset;
    motorControl(leftMotorSpeed, rightMotorSpeed);
  }
  // Seri Port üzerinden hata ayıklama (Değerleri buradan kontrol edin)
  Serial.print("Açı: ");
  Serial.print(currentAngle);
  Serial.print("Hız: ");
  Serial.print(pidOutput);
  Serial.print("PWM: ");
  Serial.println(leftMotorSpeed);
  delay(5);
}

void handleBluetoothCommand(char cmd) {
  switch (cmd) {
    case 'F': setPoint = 3.5; turnOffset = 0; break; // İleri
    case 'B': setPoint = -3.5; turnOffset = 0; break; // Geri
    case 'L': turnOffset = -30; break; // Sol
    case 'R': turnOffset = 30; break; // Sağ
    case 'S':
    default: setPoint = 0.0; turnOffset = 0; break; // Dur/Denge
  }
}

void motorControl(int leftSpeed, int rightSpeed) {
  // Sol Motor Yön Kontrolü
  if (leftSpeed > 0) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
  } else if (leftSpeed < 0) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    leftSpeed = -leftSpeed; // PWM için mutlak değere çevir
  } else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
  }
  // Sağ Motor Yön Kontrolü
  if (rightSpeed > 0) {
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
  } else if (rightSpeed < 0) {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
    rightSpeed = -rightSpeed; // PWM için mutlak değere çevir
  } else {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
  }
  // PWM donanım sınırını aşmasını engelleme
  if(leftSpeed > 255) leftSpeed = 255;
  if(rightSpeed > 255) rightSpeed = 255;
  // Gücü motorlara aktar
  analogWrite(ENA, leftSpeed);
  analogWrite(ENB, rightSpeed);
}
