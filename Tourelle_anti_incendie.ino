#include "thingProperties.h"
#include <DHT.h>
#include <WiFi.h>

const int PIN_FLAMME_AO = 1;
const int PIN_FLAMME_DO = 2;
const int PIN_SERVO     = 4;
const int PIN_VENTILO_A = 5;
const int PIN_VENTILO_B = 6;
const int PIN_BUZZER    = 7;
const int PIN_DHT       = 18;

const int SEUIL_FEU = 1500;
const int PAS_BALAYAGE = 3;
const unsigned long DUREE_MAX_SOUFFLE = 10000;
const unsigned long CONFIRMATION_ETEINT = 1000;
const unsigned long PERIODE_DHT = 5000;
const float TEMP_ALERTE = 45.0;
const bool AFFICHER_MESURES = true;

bool servoPret = false;

void servoEcrire(int a) {
  if (!servoPret) return;
  a = constrain(a, 0, 180);
  int us = map(a, 0, 180, 500, 2400);
  ledcWrite(PIN_SERVO, (uint32_t)us * 16383 / 20000);
}
DHT dht(PIN_DHT, DHT11);

int positionServo = 90;
int sensBalayage = 1;
int forceMax = 0;
int angleMax = 90;

float humidite = NAN;
unsigned long dernierDHT = 0;
bool alerteChaleurEnvoyee = false;

bool sireneActive = false;
bool tonAigu = false;
unsigned long dernierChangementTon = 0;

int lireForceFlamme() {
  long somme = 0;
  for (int i = 0; i < 4; i++) somme += analogRead(PIN_FLAMME_AO);
  return 4095 - (int)(somme / 4);
}

void ventilo(bool marche) {
  digitalWrite(PIN_VENTILO_A, marche ? HIGH : LOW);
  digitalWrite(PIN_VENTILO_B, LOW);
}

void buzzerSon(int frequence) {
  if (!ledcAttach(PIN_BUZZER, frequence, 8)) ledcChangeFrequency(PIN_BUZZER, frequence, 8);
  ledcWrite(PIN_BUZZER, 128);
}

void buzzerSilence() {
  ledcDetach(PIN_BUZZER);
  pinMode(PIN_BUZZER, INPUT);
}

void sirene(bool marche) {
  sireneActive = marche;
  if (marche) dernierChangementTon = 0;
  else buzzerSilence();
}

void majSirene() {
  if (!sireneActive) return;
  if (millis() - dernierChangementTon >= 300) {
    dernierChangementTon = millis();
    tonAigu = !tonAigu;
    buzzerSon(tonAigu ? 1400 : 800);
  }
}

void attendre(unsigned long ms) {
  unsigned long debut = millis();
  while (millis() - debut < ms) {
    ArduinoCloud.update();
    majSirene();
    delay(2);
  }
}

void allerA(int a) {
  a = constrain(a, 0, 180);
  int distance = abs(a - positionServo);
  servoEcrire(a);
  positionServo = a;
  attendre(distance * 3 + 20);
}

void lireDHT() {
  if (millis() - dernierDHT < PERIODE_DHT) return;
  dernierDHT = millis();

  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (isnan(t) || isnan(h)) {
    Serial.println("DHT11 : lecture ratée (vérifier le fil sur GPIO18)");
    return;
  }
  temperature = t;
  humidite = h;

  if (t >= TEMP_ALERTE && !alerteChaleurEnvoyee) {
    journal = "Chaleur anormale : " + String(t, 1) + " °C";
    alerteChaleurEnvoyee = true;
  }
  if (t < TEMP_ALERTE - 5) alerteChaleurEnvoyee = false;
}

int affinerVisee(int angleFeu) {
  int meilleurAngle = angleFeu;
  int meilleureForce = 0;
  for (int a = angleFeu - 12; a <= angleFeu + 12; a += 2) {
    if (a < 0 || a > 180) continue;
    allerA(a);
    int f = lireForceFlamme();
    if (f > meilleureForce) {
      meilleureForce = f;
      meilleurAngle = a;
    }
  }
  return meilleurAngle;
}

void eteindreFeu(int angleFeu) {
  angleFeu = affinerVisee(angleFeu);
  allerA(angleFeu);
  angle = angleFeu;
  journal = "ALERTE : feu détecté à " + String(angleFeu) + "°";
  Serial.println("FEU à " + String(angleFeu) + "°, extinction");

  sirene(true);
  ventilo(true);
  ventilateur = true;

  unsigned long debut = millis();
  unsigned long dernierVu = millis();
  bool eteint = false;

  while (surveillance && millis() - debut < DUREE_MAX_SOUFFLE) {
    attendre(100);
    if (lireForceFlamme() >= SEUIL_FEU) {
      dernierVu = millis();
    } else if (millis() - dernierVu >= CONFIRMATION_ETEINT) {
      eteint = true;
      break;
    }
  }

  ventilo(false);
  ventilateur = false;
  sirene(false);

  float secondes = (dernierVu - debut) / 1000.0;
  if (eteint) {
    journal = "Feu éteint en " + String(secondes, 1) + " s";
  } else if (!surveillance) {
    journal = "Extinction arrêtée : surveillance coupée";
  } else {
    journal = "ATTENTION : feu toujours présent après 10 s";
  }
  Serial.println(journal);

  attendre(2000);
  forceMax = 0;
}

void unPasDeBalayage() {
  int prochain = positionServo + sensBalayage * PAS_BALAYAGE;

  if (prochain > 180 || prochain < 0) {
    Serial.printf("Aller terminé : max %d à %d°\n", forceMax, angleMax);
    if (forceMax >= SEUIL_FEU) eteindreFeu(angleMax);
    forceMax = 0;
    sensBalayage = -sensBalayage;
    return;
  }

  allerA(prochain);
  int f = lireForceFlamme();
  if (f > forceMax) {
    forceMax = f;
    angleMax = prochain;
  }

  if (AFFICHER_MESURES) {
    Serial.printf("angle:%d force:%d DO:%d\n", prochain, f, digitalRead(PIN_FLAMME_DO));
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  pinMode(PIN_VENTILO_A, OUTPUT);
  pinMode(PIN_VENTILO_B, OUTPUT);
  ventilo(false);
  pinMode(PIN_FLAMME_DO, INPUT);
  analogReadResolution(12);

  positionServo = 90;

  dht.begin();

  surveillance = false;
  ventilateur = false;
  angle = 90;
  temperature = 0;
  journal = "Tourelle démarrée";

  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.begin(SECRET_SSID, SECRET_OPTIONAL_PASS);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(200);
  Serial.println(WiFi.status() == WL_CONNECTED ? "WiFi OK : " + WiFi.localIP().toString() : String("WiFi : pas connecté"));

  initProperties();
  ArduinoCloud.begin(ArduinoIoTPreferredConnection);
  setDebugMessageLevel(2);
  ArduinoCloud.printDebugInfo();

  buzzerSon(2000);
  delay(150);
  buzzerSilence();
}

void loop() {
  ArduinoCloud.update();

  if (!servoPret && ArduinoCloud.connected()) {
    attendre(2000);
    ledcAttach(PIN_SERVO, 50, 14);
    servoPret = true;
    servoEcrire(90);
    Serial.println("Servo activé");
  }
  majSirene();
  lireDHT();
  if (surveillance) unPasDeBalayage();
}

void onSurveillanceChange() {
  if (surveillance) {
    forceMax = 0;
    journal = "Surveillance ARMÉE : balayage en cours";
  } else {
    ventilo(false);
    ventilateur = false;
    sirene(false);
    journal = "Surveillance désarmée : contrôle manuel";
  }
}

void onVentilateurChange() {
  ventilo(ventilateur);
}

void onAngleChange() {
  if (surveillance) return;
  int a = constrain(angle, 0, 180);
  servoEcrire(a);
  positionServo = a;
}

void onJournalChange() {
  String m = journal;
  m.trim();
  m.toLowerCase();

  if (m == "etat" || m == "état") {
    String hum = isnan(humidite) ? String("?") : String(humidite, 0) + " %";
    journal = "Temp " + String(temperature, 1) + " °C | Humidité " + hum +
              " | Surveillance " + String(surveillance ? "ON" : "OFF") +
              " | Angle " + String(positionServo) + "°";
  } else if (m == "aide") {
    journal = "Commandes : etat, aide";
  }
}
