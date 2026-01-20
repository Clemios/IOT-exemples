#include <WiFi.h>
#include <PubSubClient.h>

// Identifiants WiFi
const char* ssid = "Wifios";
const char* password = "clemios-ynov";

// Configuration du Broker MQTT
const char* mqtt_server = "192.168.96.172"; // Adresse IP du serveur MQTT

WiFiClient espClient;
PubSubClient client(espClient);

// Définition du PIN utilisé
const int ledPin = 23; // GPIO23 sur l'ESP32
int clignotement = 500; // Valeur par défaut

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
  client.setCallback(callback);

  pinMode(ledPin, OUTPUT); // Définir le GPIO23 en sortie
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  unsigned long currentMillis = millis();  // Get current time

  digitalWrite(ledPin, HIGH); // Allumer la LED
  delay(clignotement);               // Attendre clignotement seconde
  digitalWrite(ledPin, LOW);  // Éteindre la LED
  delay(clignotement);               // Attendre clignotement seconde

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis; // Reset time
    afficherKPI();
  }
}


// Fonction de reconnexion MQTT
void reconnect() {
  while (!client.connected()) {
    Serial.print("🔄 Connexion MQTT...");
    if (client.connect("ESP32_Subscriber")) {
      Serial.println("✅ Connecté !");
      client.subscribe("capteur/distance"); // 🔔 S'abonne au topic
    } else {
      Serial.print("❌ Échec, code erreur : ");
      Serial.print(client.state());
      Serial.println(" => Nouvelle tentative dans 5s");
      delay(5000);
    }
  }
}

// Fonction appelée lorsqu'un message MQTT est reçu
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("📥 Message reçu : ");
  payload[length] = '\0';
  String message = String((char*)payload);
  Serial.println(message);

  // Convertir la distance en int
  float distance = message.toFloat();

  // Modifier la vitesse du clignotement (ex : distance courte = rapide)
  clignotement = map(distance, 2, 100, 100, 1000); // Min : 100ms, Max : 1s
  clignotement = constrain(clignotement, 100, 1000); // Limiter la plage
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