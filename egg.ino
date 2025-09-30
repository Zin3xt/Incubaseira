/****************** Blynk Config ******************/
#define BLYNK_TEMPLATE_ID   "TMPL6R7t1i6Ca"
#define BLYNK_TEMPLATE_NAME "INCUBASEIRA_01"
#define BLYNK_AUTH_TOKEN    "SECQ_rbNtpAM8PhjNZz1h2ToYE10RHQd"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
BlynkTimer timer;

/****************** Libraries ******************/
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

/****************** DHT Config ******************/
#define DHTPIN 4
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

/****************** LCD Config ******************/
LiquidCrystal_I2C lcd(0x27, 16, 2);

/****************** Relay Pins ******************/
#define RELAY_HEATER 25 //1
#define RELAY_TILTER 26 //2
#define RELAY_FAN 27   //3
#define RELAY_LIGHT 33 //4

/****************** WiFi Credentials ******************/
char ssid[] = "PLDT";
char pass[] = "Jerry1969";

/****************** Control Variables ******************/
float temp = 0, hum = 0;
bool heaterOn = false;         // for hysteresis control
bool manualLight = false;      // manual toggle via Blynk
unsigned long lastRotate = 0;
const unsigned long rotateInterval = 4UL * 60UL * 60UL * 1000UL; // 4 hours

/****************** Blynk Virtual Pins ******************/
// V0 = Temperature display
// V1 = Humidity display
// V2 = Egg rotation status
// V3 = Manual Light control

/****************** Blynk Light Toggle ******************/
BLYNK_WRITE(V3) {
  int value = param.asInt();
  manualLight = value;
  digitalWrite(RELAY_LIGHT, value ? LOW : HIGH); // active LOW relay
}

/****************** Heater Control with Hysteresis ******************/
void controlHeater(float t) {
  if (!heaterOn && t < 37.3) {
    heaterOn = true;
    digitalWrite(RELAY_HEATER, LOW); // ON (active LOW)
  }
  if (heaterOn && t > 37.7) {
    heaterOn = false;
    digitalWrite(RELAY_HEATER, HIGH); // OFF (active LOW)
  }
}

/****************** Fan Control ******************/
void controlFan(float t) {
  if (t > 38.5) digitalWrite(RELAY_FAN, LOW); // ON (active LOW)
  else digitalWrite(RELAY_FAN, HIGH);         // OFF
}

/****************** Light Control ******************/
void controlLight(float t) {
  // If manualLight set via Blynk → use that, else auto
  if (!manualLight) {
    // automatic mode
    if (t < 37.3) digitalWrite(RELAY_LIGHT, LOW); // ON
    else digitalWrite(RELAY_LIGHT, HIGH);         // OFF
  }
}

/****************** Read Sensors and Update Controls ******************/
void readSensors() {
  temp = dht.readTemperature();
  hum = dht.readHumidity();

  if (isnan(temp) || isnan(hum)) {
    Serial.println("Sensor Error");
    return;
  }

  controlHeater(temp);
  controlFan(temp);
  controlLight(temp);

  // LCD Display
  lcd.setCursor(0, 0);
  lcd.print("Temp:");
  lcd.print(temp, 1);
  lcd.print("C  ");

  lcd.setCursor(0, 1);
  lcd.print("Hum:");
  lcd.print(hum, 0);
  lcd.print("%  ");

  // Send to Blynk
  Blynk.virtualWrite(V0, temp);
  Blynk.virtualWrite(V1, hum);

  // Debug
  Serial.print("Temp: "); Serial.print(temp);
  Serial.print("  Hum: "); Serial.print(hum);
  Serial.print("  Heater: "); Serial.print(heaterOn);
  Serial.print("  Light: "); Serial.println(digitalRead(RELAY_LIGHT));
}

/****************** Rotate Eggs ******************/
void rotateEggs() {
  Serial.println("Rotating eggs...");
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Rotating eggs...");

  digitalWrite(RELAY_TILTER, LOW); // ON (active LOW)
  Blynk.virtualWrite(V2, "Eggs Rotated");
  delay(5000); // motor runs for 5 sec
  digitalWrite(RELAY_TILTER, HIGH); // OFF (active LOW)

  lastRotate = millis();
  lcd.clear();
}

/****************** Setup ******************/
void setup() {
  Serial.begin(115200);
  dht.begin();
  lcd.init();
  lcd.backlight();

  pinMode(RELAY_HEATER, OUTPUT);
  pinMode(RELAY_TILTER, OUTPUT);
  pinMode(RELAY_FAN, OUTPUT);
  pinMode(RELAY_LIGHT, OUTPUT);

  // OFF initially (active LOW)
  digitalWrite(RELAY_HEATER, HIGH);
  digitalWrite(RELAY_TILTER, HIGH);
  digitalWrite(RELAY_FAN, HIGH);
  digitalWrite(RELAY_LIGHT, HIGH);

  // Connect to Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  lcd.setCursor(0, 0);
  lcd.print("Incubator Start");
  delay(2000);
  lcd.clear();

  // Timers
  timer.setInterval(2000L, readSensors); // every 2 seconds
}

/****************** Loop ******************/
void loop() {
  Blynk.run();
  timer.run();

  // Automatic egg rotation
  if (millis() - lastRotate >= rotateInterval) {
    rotateEggs();
  }
}
