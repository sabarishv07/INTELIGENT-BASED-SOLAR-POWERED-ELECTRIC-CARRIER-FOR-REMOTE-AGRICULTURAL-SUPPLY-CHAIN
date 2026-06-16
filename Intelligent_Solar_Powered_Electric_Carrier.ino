
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <HX711_ADC.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

#define TRIG 9
#define ECHO 10

HX711_ADC LoadCell(3, 2);

#define VOLTAGE_PIN A0
#define CURRENT_PIN A1
#define RAIN_PIN 5
#define BUZZER 6

float base = 0;
bool screenToggle = false;

void setup() {
  Serial.begin(9600);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(RAIN_PIN, INPUT);
  pinMode(BUZZER, OUTPUT);

  lcd.init();
  lcd.backlight();
  dht.begin();

  LoadCell.begin();
  LoadCell.start(2000);

  Serial.println("Keep EMPTY...");
  delay(3000);

  LoadCell.tare();

  for (int i = 0; i < 30; i++) {
    LoadCell.update();
    base += LoadCell.getData();
    delay(20);
  }
  base /= 30;

  lcd.clear();
}

void loop() {

  float temp = dht.readTemperature();

  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  long duration = pulseIn(ECHO, HIGH, 20000);
  float distance = duration * 0.034 / 2;

  float weight = 0;

  if (LoadCell.update()) {
    float raw = LoadCell.getData();
    weight = (raw - base) / 5.0;
    if (weight < 0.02) weight = 0;
  }

  float voltage = analogRead(A0) * (5.0 / 1023.0) * 5;
  float current = (analogRead(A1) - 512) * (5.0 / 1023.0) / 0.185;

  int rain = digitalRead(RAIN_PIN);

  Serial.print(temp); Serial.print("@");
  Serial.print(distance); Serial.print("#");
  Serial.print(weight); Serial.print("$");
  Serial.print(voltage); Serial.print("%");
  Serial.print(current); Serial.print("&");
  Serial.print(rain == 0 ? 1 : 0); Serial.print("^");

  bool alert = false;
  if(temp > 40) alert = true;
  if(distance < 12) alert = true;
  if(weight > 1) alert = true;
  if(voltage > 15) alert = true;
  if(current > 3) alert = true;
  if(rain == 0) alert = true;

  digitalWrite(BUZZER, alert ? HIGH : LOW);

  lcd.clear();

  if (!screenToggle) {
    lcd.setCursor(0,0);
    lcd.print("D:");
    lcd.print(distance,0);
    lcd.print(" R:");
    lcd.print(rain == 0 ? 1 : 0);

    lcd.setCursor(0,1);
    lcd.print("V:");
    lcd.print(voltage,1);
    lcd.print(" I:");
    lcd.print(current,1);
  } else {
    lcd.setCursor(0,0);
    lcd.print("Weight:");

    lcd.setCursor(0,1);
    lcd.print(weight,2);
    lcd.print(" kg");
  }

  screenToggle = !screenToggle;

  delay(1500);
}
