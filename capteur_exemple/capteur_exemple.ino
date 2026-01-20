#include <WiFi.h>
#include <PubSubClient.h>

// Identifiants WiFi
const char* ssid = "Wifios";
const char* password = "clemios-ynov";

// Configuration du Broker MQTT
const char* mqtt_server = "192.168.96.172"; // Adresse IP du serveur MQTT

WiFiClient espClient;
PubSubClient client(espClient);

// Définition des broches
const int trigPin = 5;  // Broche Trig sur ESP32
const int echoPin = 18; // Broche Echo (⚠️ Avec diviseur de tension)

// Vitesse du son en cm/µs
const float vitesseSon = 0.0343 / 2;

unsigned long previousMillis = 0;
const long interval = 5000; // 5 second delay

void setup() {
  Serial.setDebugOutput(false);
  Serial.begin(9600); // Initialisation du moniteur série
  delay(5000);

  // Connexion au WiFi
  Serial.print("Connexion au WiFi...");
  WiFi.persistent(false);
  WiFi.begin(ssid, password);

  // Attendre la connexion
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n✅ Connecté au WiFi !");
  Serial.print("Adresse IP : ");
  Serial.println(WiFi.localIP());
  
  // Connexion au broker MQTT
  client.setServer(mqtt_server, 1883);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  unsigned long currentMillis = millis();  // Get current time
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis; // Reset time
    afficherKPI();
  }

  // Envoyer une impulsion de 10µs sur Trig
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Lire le temps de l'écho en microsecondes
  long duree = pulseIn(echoPin, HIGH);

  // Calculer la distance en cm
  float distance = duree * vitesseSon;

  // Affichage sur le moniteur série
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  // Publier la distance sur MQTT
  char message[10];
  dtostrf(distance, 6, 2, message); // Convertir float en char*

  Serial.print("📡 Envoi MQTT : ");
  Serial.println(message);

  client.publish("capteur/distance", message); // Publie sur le topic MQTT

  delay(1000); // Pause entre les mesures
}

// Fonction de reconnexion MQTT
void reconnect() {
  while (!client.connected()) {
    Serial.print("🔄 Connexion MQTT...");
    if (client.connect("ESP32_Publisher")) {
      Serial.println("✅ Connecté !");
    } else {
      Serial.print("❌ Échec, code erreur : ");
      Serial.print(client.state());
      Serial.println(" => Nouvelle tentative dans 5s");
      delay(5000);
    }
  }
}

// Fonction pour afficher les KPI système
void afficherKPI() {
  Serial.println("========== KPI ESP32 ==========");

  // Vérification de la tension de la batterie interne (ADC1_CHANNEL_0 si dispo)
  float tension = (analogRead(35) / 4095.0) * 3.3 * 2; // Hypothèse : diviseur de tension
  Serial.print("Tension (V) : ");
  Serial.println(tension, 2);

  // Utilisation de la RAM
  Serial.print("Mémoire libre (bytes) : ");
  Serial.println(esp_get_free_heap_size());

  // Fréquence du processeur
  Serial.print("Fréquence CPU (MHz) : ");
  Serial.println(getCpuFrequencyMhz());

  // Vérification du cœur utilisé
  Serial.print("Thread exécuté sur CPU : ");
  Serial.println(xPortGetCoreID());

  Serial.println("================================");
}