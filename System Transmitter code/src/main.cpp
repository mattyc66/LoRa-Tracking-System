#include <Arduino.h>
#include <Adafruit_INA219.h>
#include <EByte_LoRa_E220_library.h>
#include <TinyGPSPlus.h>

const long Baudrate = 9600;
const char RX_pin = 16;
const char TX_pin = 17;
const char GPS_RX = 25;
const char GPS_TX = 26;
const char MO = 23;
const char MI = 19;
const char AUX = 39;

HardwareSerial gpsSerial(1);
LoRa_E220 e220ttl(&Serial2, AUX, MO, MI);
Adafruit_INA219 ina; 
TinyGPSPlus GPS;

void setup() {
  Serial.begin(115200);
  ina.begin();
  Serial2.begin(Baudrate, SERIAL_8N1, RX_pin, TX_pin);
  gpsSerial.begin(Baudrate, SERIAL_8N1, GPS_RX, GPS_TX);
  e220ttl.begin();
  Serial.println("LoRa Module Initialised");


  ResponseStructContainer c = e220ttl.getConfiguration();
  Configuration configuration = *(Configuration*) c.data;
  Serial.println("current channel: " + String(configuration.CHAN));
  configuration.CHAN = 6;

  ResponseStatus rs = e220ttl.setConfiguration(configuration, WRITE_CFG_PWR_DWN_SAVE);
  if (rs.code ==1 ) {
    Serial.println("channel set to 868MHz.");
  } else {
    Serial.println("Failed to set channel" + rs.getResponseDescription());
  }
}

void upload() {
  String Latitude = String(GPS.location.lat(),6);
  String Longitude = String(GPS.location.lng(),6);
  unsigned long timestamp = millis();
  int sat = GPS.satellites.value();
  float busVoltage = ina.getBusVoltage_V();
  float current_mA = ina.getCurrent_mA();
  float power_mW = ina.getPower_mW();

    String payload = String(timestamp) + "," + Latitude + "," + Longitude + "," + 
                   String(sat) + "," + 
                   String(busVoltage, 2) + "," + 
                   String(current_mA, 2) + "," + 
                   String(power_mW, 2);
  ResponseStatus rs = e220ttl.sendMessage(payload);

  if (rs.code == 1) {
    Serial.println("---- Payload Sent ----");
    Serial.print("Timestamp: "); Serial.println(timestamp);
    Serial.print("Latitude: "); Serial.println(Latitude);
    Serial.print("Longitude: "); Serial.println(Longitude);
    Serial.print("Satellites: "); Serial.println(sat);
    Serial.print("Voltage (V): "); Serial.println(busVoltage, 2);
    Serial.print("Current (mA): "); Serial.println(current_mA, 2);
    Serial.print("Power (mW): "); Serial.println(power_mW, 2);
    Serial.println("----------------------");
  } else {
    Serial.print("Failed to send message: ");
    Serial.println(rs.getResponseDescription());
  }
}


void loop() {
  static unsigned long lastUpload = 0;
  static unsigned long lastMsg = 0;

  while (gpsSerial.available() > 0) {
    char incomingByte = gpsSerial.read();
    GPS.encode(incomingByte);
  }

  if (GPS.location.isValid()) {
    if (millis() - lastUpload > 5000) { // 5s
        upload();
        lastUpload = millis();
    }
  } else {
    if (millis() - lastMsg > 5000) { // 5s
        Serial.println("waiting for satellite lock...");
        lastMsg = millis(); 
    }
  }
}