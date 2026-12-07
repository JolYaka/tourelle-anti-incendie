#include "arduino_secrets.h"
#include <ArduinoIoTCloud.h>
#include <Arduino_ConnectionHandler.h>

const char DEVICE_LOGIN_NAME[] = SECRET_DEVICE_ID;

const char SSID[]       = SECRET_SSID;
const char PASS[]       = SECRET_OPTIONAL_PASS;
const char DEVICE_KEY[] = SECRET_DEVICE_KEY;

void onSurveillanceChange();
void onVentilateurChange();
void onAngleChange();
void onJournalChange();

bool surveillance;
bool ventilateur;
int angle;
float temperature;
String journal;

void initProperties() {
  ArduinoCloud.setBoardId(DEVICE_LOGIN_NAME);
  ArduinoCloud.setSecretDeviceKey(DEVICE_KEY);
  ArduinoCloud.addProperty(surveillance, READWRITE, ON_CHANGE, onSurveillanceChange);
  ArduinoCloud.addProperty(ventilateur, READWRITE, ON_CHANGE, onVentilateurChange);
  ArduinoCloud.addProperty(angle, READWRITE, ON_CHANGE, onAngleChange);
  ArduinoCloud.addProperty(temperature, READ, ON_CHANGE, NULL);
  ArduinoCloud.addProperty(journal, READWRITE, ON_CHANGE, onJournalChange);
}

WiFiConnectionHandler ArduinoIoTPreferredConnection(SSID, PASS);
