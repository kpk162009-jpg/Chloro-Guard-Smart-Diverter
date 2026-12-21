/*
 * Project: Chloro-Guard - Electrochemical Chloride-Selective Smart Diverter
 * Team: IGNITE X5 | KPR Institute of Engineering and Technology
 * Board: ESP32
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>
#include <math.h>

// -------------------- Pin Definitions --------------------
#define SENSOR_PIN    34  // LM358 buffer output (via 10k + 100nF RC filter)
#define SERVO_PIN     13  // MG996R servo signal (external 5V power)
#define RED_LED_PIN   12  // Bypass / Divert indicator (220 ohm)
#define GREEN_LED_PIN 14  // Safe / Main Tank indicator (220 ohm)
// I2C OLED uses default ESP32 pins: SDA = GPIO 21, SCL = GPIO 22

// -------------------- OLED Configuration -----------------
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// -------------------- Servo Configuration ----------------
Servo diverterServo;
const int SERVO_SAFE_ANGLE   = 0;   // Main Tank route
const int SERVO_DIVERT_ANGLE = 90;  // Bypass Sump route

// -------------------- Control Thresholds -----------------
const float THRESHOLD_MGL  = 250.0f; // BIS IS 10500 reference threshold
const float HYSTERESIS_MGL = 30.0f;  // Returns to SAFE below 220 mg/L
bool isDiverting = false;

// -------------------- ADC & Calibration ------------------
const int NUM_SAMPLES = 60;         // 60-sample average
const float ADC_MAX   = 4095.0f;    // 12-bit ESP32 ADC
const float V_REF     = 3.3f;       // ESP32 reference voltage

// Two-point logarithmic calibration reference points (mg/L)
const float CAL_CONC_LOW  = 30.0f;
const float CAL_CONC_HIGH = 300.0f;

// Example voltages based on the ideal -59.16 mV/decade Nernst slope near 1.65 V.
// Replace these with your actual measured voltages during calibration.
const float V_CAL_LOW  = 1.750f;    // Measured voltage at 30 mg/L
const float V_CAL_HIGH = 1.691f;    // Measured voltage at 300 mg/L

void setup() {
  Serial.begin(115200);

  // Configure LEDs
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);

  // Configure ADC
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db); // Approximate 0 - 3.3V input range

  // Configure Servo
  diverterServo.attach(SERVO_PIN);
  diverterServo.write(SERVO_SAFE_ANGLE);

  // Initialize OLED
  Wire.begin(21, 22);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 OLED allocation failed"));
    for (;;); // Halt if display is not found
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 20);
  display.println("IGNITE X5");
  display.println("CHLORO-GUARD INIT...");
  display.display();
  delay(1500);
}

// Average 60 ADC samples and convert to voltage
float readAveragedVoltage() {
  long sum = 0
