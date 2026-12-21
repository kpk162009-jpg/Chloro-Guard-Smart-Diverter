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
const float THRESHOLD_MGL  = 250.0; // BIS IS 10500 reference threshold
const float HYSTERESIS_MGL = 30.0;  // Returns to SAFE below 220 mg/L
bool isDiverting = false;

// -------------------- ADC & Calibration ------------------
const int NUM_SAMPLES = 60;         // 60-sample moving average
const float ADC_MAX   = 4095.0;     // 12-bit ESP32 ADC
const float V_REF     = 3.3;        // ESP32 reference voltage

// Two-point logarithmic calibration reference points (mg/L)
const float CAL_CONC_LOW  = 30.0;
const float CAL_CONC_HIGH = 300.0;

// Replace these with your actual measured voltages (in Volts) during calibration
// (Ideal Nernst slope is -59.16 mV per decade around the 1.65V virtual ground)
const float V_CAL_LOW  = 1.750;     // Measured voltage at 30 mg/L
const float V_CAL_HIGH = 1.691;     // Measured voltage at 300 mg/L

void setup() {
  Serial.begin(115200);

  // Configure LEDs
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);

  // Configure ADC
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db); // Full 0 - 3.3V range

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
  long sum = 0;
  for (int i = 0; i < NUM_SAMPLES; i++) {
    sum += analogRead(SENSOR_PIN);
    delay(5);
  }
  float avgADC = (float)sum / NUM_SAMPLES;
  return (avgADC / ADC_MAX) * V_REF;
}

// Two-point logarithmic (Nernst) calibration
float estimateChloride(float voltage) {
  float logLow  = log10(CAL_CONC_LOW);
  float logHigh = log10(CAL_CONC_HIGH);

  float slope = (logHigh - logLow) / (V_CAL_HIGH - V_CAL_LOW);
  float logConc = logLow + slope * (voltage - V_CAL_LOW);

  float conc = pow(10.0, logConc);
  return constrain(conc, 0.0, 2000.0); // Keep display within reasonable bounds
}

void updateDisplay(float chlorideMgL, float voltage) {
  display.clearDisplay();

  // Header
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("IGNITE X5: CHLORO-GUARD");

  // Live Concentration
  display.setTextSize(2);
  display.setCursor(0, 16);
  display.print((int)round(chlorideMgL));
  display.setTextSize(1);
  display.println(" mg/L");

  // Operating Mode & Valve State
  display.setCursor(0, 40);
  if (isDiverting) {
    display.println("MODE: DIVERT (>250)");
    display.setCursor(0, 52);
    display.println("VALVE: 90d DRAIN");
  } else {
    display.println("MODE: SAFE (<=250)");
    display.setCursor(0, 52);
    display.println("VALVE: 0d MAIN TANK");
  }

  display.display();
}

void loop() {
  float voltage = readAveragedVoltage();
  float chlorideMgL = estimateChloride(voltage);

  // Threshold & Hysteresis Decision Logic
  if (!isDiverting && chlorideMgL > THRESHOLD_MGL) {
    isDiverting = true;
  } else if (isDiverting && chlorideMgL < (THRESHOLD_MGL - HYSTERESIS_MGL)) {
    isDiverting = false;
  }

  // Actuate Servo and LEDs
  if (isDiverting) {
    diverterServo.write(SERVO_DIVERT_ANGLE);
    digitalWrite(RED_LED_PIN, HIGH);
    digitalWrite(GREEN_LED_PIN, LOW);
  } else {
    diverterServo.write(SERVO_SAFE_ANGLE);
    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(GREEN_LED_PIN, HIGH);
  }

  // Update OLED and Serial Monitor
  updateDisplay(chlorideMgL, voltage);

  Serial.print("Voltage: ");
  Serial.print(voltage, 3);
  Serial.print(" V | Cl-: ");
  Serial.print(chlorideMgL, 1);
  Serial.print(" mg/L | State: ");
  Serial.println(isDiverting ? "DIVERT" : "SAFE");

  delay(500);
}
