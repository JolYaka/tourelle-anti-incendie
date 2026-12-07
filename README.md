# Tourelle anti-incendie connectée

Tourelle à base d'ESP32-S3 qui cherche une flamme toute seule, prévient le téléphone et essaie de l'éteindre avec un ventilateur. Elle se pilote depuis l'application Arduino IoT Remote.

## Fonctionnement

- **Détecter** : un capteur de flamme infrarouge monté sur un servomoteur balaie de 0 à 180° par pas de 3°. À chaque pas, la tourelle mesure la force de la flamme et retient l'angle où elle est la plus forte.
- **Alerter** : si la force dépasse le seuil, la tourelle vise la flamme, la sirène sonne et un message arrive sur le téléphone.
- **Éteindre** : le ventilateur souffle jusqu'à ce que la flamme disparaisse (10 s au maximum). Le feu est considéré éteint après 1 s sans flamme.
- **Piloter** : surveillance, angle et ventilateur se commandent depuis le téléphone. Le DHT11 envoie la température toutes les 5 s, avec une alerte au-delà de 45 °C.

Résultat mesuré : flamme éteinte en 2,4 à 3,3 s, à une distance de 15 à 30 cm.

## Matériel

| Composant | Rôle |
|---|---|
| ESP32-S3 (WROOM-1 N16R8) | Carte principale, WiFi |
| Capteur de flamme IR (sorties AO et DO) | Voir la flamme |
| Servomoteur SG90 | Orienter la tête de 0 à 180° |
| Module ventilateur L9110 | Souffler la flamme |
| Module buzzer | Sirène |
| DHT11 | Température et humidité |
| Support 4 piles AA + interrupteur | Alimenter le servo et le ventilateur |

## Branchements

| Composant | Broches |
|---|---|
| Capteur de flamme | AO -> GPIO1, DO -> GPIO2, + -> 3V3, G -> GND |
| Servo SG90 | signal -> GPIO4, + -> piles, - -> GND |
| Module L9110 | INA -> GPIO5, INB -> GPIO6, VCC -> piles, GND -> GND |
| Buzzer | S -> GPIO7, + -> 3V3, - -> GND |
| DHT11 | S -> GPIO18, + -> 3V3, - -> GND |

Le GND des piles doit être relié au GND de l'ESP32. Le + des piles ne doit jamais être relié à l'ESP32.

Ordre d'alimentation : piles allumées avant de brancher l'USB, et USB débranché avant d'éteindre les piles. Sinon le servo et le ventilateur s'alimentent par les broches de la carte et elle redémarre en boucle.

## Arduino Cloud

Variables du Thing (noms et types exacts) :

| Variable | Type | Widget |
|---|---|---|
| `surveillance` | Boolean, lecture et écriture | Interrupteur |
| `ventilateur` | Boolean, lecture et écriture | Interrupteur |
| `angle` | Integer, lecture et écriture | Curseur 0 à 180 |
| `temperature` | Floating Point, lecture seule | Valeur ou graphique |
| `journal` | Character String, lecture et écriture | Messenger |

Dans le Messenger, `etat` renvoie la température, l'humidité, l'état de la surveillance et l'angle.

## Installation

1. Copier `arduino_secrets.example.h` en `arduino_secrets.h` et le remplir (WiFi 2,4 GHz, identifiants de l'appareil Arduino Cloud).
2. Bibliothèques : ArduinoIoTCloud, DHT sensor library (Adafruit) et Adafruit Unified Sensor.
3. Carte : ESP32S3 Dev Module, avec USB CDC On Boot activé.
4. Téléverser, puis appuyer sur RST.
