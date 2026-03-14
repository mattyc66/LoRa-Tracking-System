#include <Arduino.h>
#include <EByte_LoRa_E220_library.h>


const char RX_pin = 16;
const char TX_pin = 17;
const char MO = 23;
const char MI = 19;
const char AUX = 25;

LoRa_E220 e220ttl(&Serial2, AUX, MO, MI); 

void setup() {
  Serial.begin(115200);

  Serial2.begin(9600, SERIAL_8N1, RX_pin, TX_pin);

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

void receive() {
  ResponseContainer rc = e220ttl.receiveMessage();
  if (rc.status.code == 1) {
    Serial.println("----payload received----");
    Serial.println("Raw: "+ rc.data);

    int Index = 0;
    String fields[7];
    String Temp = "";
    for (unsigned int i = 0; i < rc.data.length(); i++) {
      if (rc.data[i] == ',') {
        fields[Index++] = Temp;
        Temp = "";
      } else {
        Temp += rc.data[i];
      }
    }
    
    fields[Index] = Temp;

    Serial.print("Timestamp: "); Serial.println(fields[0]);
    Serial.print("Latitude: "); Serial.println(fields[1]);
    Serial.print("Longitude: "); Serial.println(fields[2]);
    Serial.print("Satellites: "); Serial.println(fields[3]);
    Serial.print("volatage (V):"); Serial.println(fields[4]);
    Serial.print("Current (mA): "); Serial.println(fields[5]);
    Serial.print("Power (mW): "); Serial.println(fields[6]);
    Serial.println("------------------------");
  } else {
    Serial.print("Error: ");
    Serial.println(rc.status.getResponseDescription());
  }
}

void loop() {
  while (e220ttl.available() > 0) {
    receive();
  }
  delay(10);
}
