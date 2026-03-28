#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <OneWire.h>
#include <DallasTemperature.h>

#define PH_PIN A0
#define TDS_PIN A1
#define TURBIDITY_PIN A2
#define TEMP_PIN 5   // DS18B20 data pin
#define GREEN_LED 7
#define YELLOW_LED 8
#define RED_LED 9

LiquidCrystal_I2C lcd(0x27, 16, 2);
OneWire oneWire(TEMP_PIN);
DallasTemperature sensors(&oneWire);

int phRaw, tdsRaw, turbidityRaw;
float temperatureC;

// --- Scoring Functions ---
int getPhScore(float phValue) {
  if (phValue >= 6.5 && phValue <= 7.5) return 100;
  if ((phValue >= 6.0 && phValue < 6.5) || (phValue > 7.5 && phValue <= 8.0)) return 80;
  if ((phValue >= 5.5 && phValue < 6.0) || (phValue > 8.0 && phValue <= 8.5)) return 60;
  if ((phValue >= 5.0 && phValue < 5.5) || (phValue > 8.5 && phValue <= 9.0)) return 40;
  return 20;
}

int getTdsScore(int tdsValue) {
  if (tdsValue <= 100) return 100;
  if (tdsValue <= 300) return 80;
  if (tdsValue <= 500) return 60;
  if (tdsValue <= 1000) return 40;
  return 20;
}

int getTurbidityScore(int ntu) {
  if (ntu <= 1) return 100;
  if (ntu <= 5) return 80;
  if (ntu <= 20) return 60;
  if (ntu <= 50) return 40;
  return 20;
}

int getTempScore(float tempC) {
  if (tempC >= 20 && tempC <= 28) return 100;
  if (tempC >= 29 && tempC <= 32) return 80;
  if (tempC >= 15 && tempC <= 19) return 60;
  if ((tempC >= 10 && tempC <= 14) || (tempC >= 33 && tempC <= 35)) return 40;
  return 20;
}

void getClassification(int wai, char* classification, size_t size) {
  if (wai >= 90) strncpy(classification, "Medical Use", size);
  else if (wai >= 75) strncpy(classification, "Drinkable", size);
  else if (wai >= 50) strncpy(classification, "Domestic", size);
  else if (wai >= 30) strncpy(classification, "Agricultural", size);
  else if (wai >= 10) strncpy(classification, "Industrial", size);
  else strncpy(classification, "Unsafe", size);
}

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Smart Water");
  lcd.setCursor(0, 1);
  lcd.print("Classifier...");
  delay(2000);
  lcd.clear();
  sensors.begin();
  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
}

void loop() {
  phRaw = analogRead(PH_PIN);
  tdsRaw = analogRead(TDS_PIN);
  turbidityRaw = analogRead(TURBIDITY_PIN);

  sensors.requestTemperatures();
  temperatureC = sensors.getTempCByIndex(0);

  // --- Example calibration (adjust these) ---
  float phValue = map(phRaw, 0, 1023, 0, 14);  // pH scaling (approximation)
  int tdsValue = map(tdsRaw, 0, 1023, 0, 1000); // ppm
  int turbidityValue = map(turbidityRaw, 0, 1023, 0, 100); // NTU

  int phScore = getPhScore(phValue);
  int tdsScore = getTdsScore(tdsValue);
  int turbidityScore = getTurbidityScore(turbidityValue);
  int tempScore = getTempScore(temperatureC);

  float wAI = (phScore * 0.3) + (tdsScore * 0.3) + (turbidityScore * 0.25) + (tempScore * 0.15);
  char classification[16];
  getClassification((int)wAI, classification, sizeof(classification));

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WAI:");
  lcd.print((int)wAI);
  lcd.print(" ");
  lcd.setCursor(0, 1);
  lcd.print(classification);

  // Turn off all LEDs first
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW);

  // Light LEDs based on WAI classification
  if (wAI >= 75) {
      digitalWrite(GREEN_LED, HIGH);  // Good water
    }
  else if (wAI >= 50) {
      digitalWrite(YELLOW_LED, HIGH); // Medium water
    }
  else {
      digitalWrite(RED_LED, HIGH);    // Poor/unsafe water
    }


  Serial.print("pH: "); Serial.print(phValue);
  Serial.print(" | TDS: "); Serial.print(tdsValue);
  Serial.print(" | Turb: "); Serial.print(turbidityValue);
  Serial.print(" | Temp: "); Serial.print(temperatureC);
  Serial.print("C | WAI: "); Serial.println(wAI);

  delay(3000);
}
