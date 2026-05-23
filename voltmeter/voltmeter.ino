/*
 * Battery Tester - Icon + Volt + % + Status
 * ESP32-C3 + OLED 1.3" SH1106 White + Zener Auto-Detect
 * 
 * Layout: เว้นบน 14 pixel เพื่อหลบ dead pixel แถวบนที่หนาขึ้น
 * (นำเส้นคั่นออก และจัด Layout ใหม่ให้สมดุลพอดีจอ)
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// ====== Pin Definitions ======
#define PIN_9V        0       // GPIO0 - ADC ผ่าน R1, R2 divider
#define PIN_15V       1       // GPIO1 - ADC ตรง + Zener clamp
#define I2C_SDA       8
#define I2C_SCL       9

// ====== Voltage Divider ======
#define R1            20000.0
#define R2            10000.0
#define ADC_REF       3.3
#define ADC_RES       4095.0

// ====== Calibration ======
float calibration9V  = 0.7023;
float calibration15V = 0.9818;

// ====== Detection Thresholds ======
#define ZENER_CLAMP_LEVEL    1.7
#define MIN_15V_LEVEL        0.30

// ====== Mode ======
enum BatteryMode { MODE_NONE, MODE_9V, MODE_15V };

// ====== OLED ======
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_ADDR     0x3C    // ถ้าจอไม่ขึ้นลองเปลี่ยนเป็น 0x3D
Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

unsigned long lastDisplayUpdate = 0;
const unsigned long DISPLAY_INTERVAL = 500;

// ====== Struct ======
struct BatteryStatus {
  String label;
  int percent;
};

// ====== Function Prototypes ======
float readVoltage(int pin);
BatteryMode detectMode(float v15);
BatteryStatus getStatus9V(float v);
BatteryStatus getStatus15V(float v);
void drawBatteryIcon(int x, int y, int percent);
void updateDisplay(BatteryMode mode, float voltage, BatteryStatus status);

// ====== Setup ======
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  
  Wire.begin(I2C_SDA, I2C_SCL);
  delay(250);
  
  if (!display.begin(OLED_ADDR, true)) {
    Serial.println("OLED not found!");
    while (1);
  }
  
  // Splash screen (ขยับลงมาหลบเดดพิกเซล)
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);
  display.setCursor(10, 20);
  display.println("Battery Tester");
  display.setCursor(20, 35);
  display.println("Auto-Detect");
  display.setCursor(40, 50);
  display.println("v1.1");
  display.display();
  delay(1500);
  
  Serial.println("\n========================================");
  Serial.println("  Battery Tester - Auto Detect (New Layout)");
  Serial.println("========================================");
}

// ====== Read Voltage (Averaged) ======
float readVoltage(int pin) {
  long sum = 0;
  const int samples = 30;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(pin);
    delay(2);
  }
  return (sum / (float)samples / ADC_RES) * ADC_REF;
}

// ====== Auto-Detect Mode ======
BatteryMode detectMode(float v15) {
  if (v15 > ZENER_CLAMP_LEVEL) return MODE_9V;
  else if (v15 > MIN_15V_LEVEL) return MODE_15V;
  else return MODE_NONE;
}

// ====== Battery Status ======
BatteryStatus getStatus9V(float v) {
  BatteryStatus s;
  if (v >= 8.5)       { s.label = "EXCELLENT"; s.percent = 100; }
  else if (v >= 7.5)  { s.label = "GOOD";      s.percent = 75; }
  else if (v >= 6.5)  { s.label = "OK";         s.percent = 50; }
  else if (v >= 5.4)  { s.label = "LOW";        s.percent = 25; }
  else                { s.label = "DEAD";       s.percent = 0; }
  return s;
}

  BatteryStatus getStatus15V(float v) {
  BatteryStatus s;
  if (v >= 1.50)      { s.label = "EXCELLENT"; s.percent = 100; }
  else if (v >= 1.35) { s.label = "GOOD";      s.percent = 75; }
  else if (v >= 1.20) { s.label = "OK";         s.percent = 50; }
  else if (v >= 1.05) { s.label = "LOW";        s.percent = 25; }
  else                { s.label = "DEAD";       s.percent = 0; }
  return s;
}

// ====== Draw Battery Icon ======
// วาดที่ (x, y) ขนาด 50×20 pixel แสดง 4 ขีดตาม percent
void drawBatteryIcon(int x, int y, int percent) {
  display.drawRect(x, y, 50, 20, SH110X_WHITE);
  display.drawRect(x + 1, y + 1, 48, 18, SH110X_WHITE);
  
  // ขั้วบวกทางขวา
  display.fillRect(x + 50, y + 5, 3, 10, SH110X_WHITE);
  
  int barWidth = 10;
  int gap = 2;
  int startX = x + 4;
  int startY = y + 4;
  
  int numBars = percent / 25;
  if (percent > 0 && numBars == 0) numBars = 1;
  
  for (int i = 0; i < 4; i++) {
    if (i < numBars) {
      display.fillRect(startX + i * (barWidth + gap), startY, barWidth, 12, SH110X_WHITE);
    }
  }
}

// ====== OLED Display Update ======
void updateDisplay(BatteryMode mode, float voltage, BatteryStatus status) {
  display.clearDisplay();
  
  // ===== แถวที่ 1: Header (ขยับลงมาเริ่มที่ Y: 14 เพื่อหลบ Dead Pixel) =====
  display.setTextSize(1);
  display.setCursor(0, 14);
  
  if (mode == MODE_9V) {
    display.print("9V Battery");
  } else if (mode == MODE_15V) {
    display.print("1.5V Battery");
  } else {
    display.print("No Battery");
  }
  
  
  // ===== แถวที่ 2: ส่วนกลาง (Icon + Volt + %) =====
  // ขยับ Icon ลงมาที่ Y: 28 (ลดความสูงลงเหลือ 20px เพื่อประหยัดพื้นที่แนวตั้ง)
  drawBatteryIcon(2, 28, status.percent);
  
  // Voltage (ขวา ตัวใหญ่) ขยับลงมาที่ Y: 26
  // Voltage (ขวา) 
  if (mode == MODE_NONE) {
    display.setTextSize(2);
    display.setCursor(64, 26);
    display.print("--.--");
  } else {
    // แสดงตัวเลขแรงดันขนาดใหญ่ (Size 2)
    display.setTextSize(2);
    display.setCursor(62, 26); // ขยับซ้ายมานิดหน่อยเพื่อเพิ่มพื้นที่
    display.print(voltage, 2);
    
    // แสดงหน่วย V ตัวเล็ก (Size 1) ต่อท้ายด้านบน เพื่อความสวยงามและไม่ล้นจอ
    display.setTextSize(1);
    display.print(" V");
  }
  
  // Percent (ขวา ตัวเล็ก) ขยับลงมาที่ Y: 43
  display.setTextSize(1);
  display.setCursor(62, 43);
  if (mode == MODE_NONE) {
    display.print("---");
  } else {
    display.print(status.percent);
    display.print(" %");
  }
  
  // ===== แถวที่ 3: Status ด้านล่างสุด (Y: 56 พอดีขอบล่างจอ) =====
  display.setTextSize(1);
  
  if (mode == MODE_NONE) {
    display.setCursor(20, 56);
    display.print("Insert Battery");
  } else {
    String fullText = "Status: " + status.label;
    int textWidth = fullText.length() * 6; // ตัวอักษร size 1 กว้างประมาณ 6px
    int x = (SCREEN_WIDTH - textWidth) / 2;
    if (x < 0) x = 0;
    display.setCursor(x, 56);
    display.print(fullText);
  }
  
  display.display();
}

// ====== Main Loop ======
void loop() {
  float v_adc_0 = readVoltage(PIN_9V);
  float v_adc_1 = readVoltage(PIN_15V);
  
  BatteryMode mode = detectMode(v_adc_1);
  
  float vBattery = 0;
  BatteryStatus status;
  
  if (mode == MODE_9V) {
    vBattery = v_adc_0 * ((R1 + R2) / R2) * calibration9V;
    status = getStatus9V(vBattery);
  } 
  else if (mode == MODE_15V) {
    vBattery = v_adc_1 * calibration15V;
    status = getStatus15V(vBattery);
  }
  else {
    status.label = "NONE";
    status.percent = 0;
  }
  
  if (millis() - lastDisplayUpdate > DISPLAY_INTERVAL) {
    updateDisplay(mode, vBattery, status);
    
    Serial.print("Mode=");
    if (mode == MODE_9V) Serial.print("9V  ");
    else if (mode == MODE_15V) Serial.print("1.5V");
    else Serial.print("None");
    
    Serial.print(" | V_GPIO0=");
    Serial.print(v_adc_0, 3);
    Serial.print("V | V_GPIO1=");
    Serial.print(v_adc_1, 3);
    Serial.print("V | V_Battery=");
    Serial.print(vBattery, 2);
    Serial.print("V | ");
    Serial.print(status.percent);
    Serial.print("% | ");
    Serial.println(status.label);
    
    lastDisplayUpdate = millis();
  }
  
  delay(50);
}