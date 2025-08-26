/*********
  - kirim string/int/float (async w/ callback)
  - baca /Lamp/Light (get sync) dan kontrol LED_BUILTIN
  Library: FirebaseClient (Mobizt)
*********/
#define ENABLE_USER_AUTH
#define ENABLE_DATABASE

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <FirebaseClient.h>

// --- ganti sesuai jaringan & project ---
#define WIFI_SSID "Hotspot"
#define WIFI_PASSWORD "1234567890x"

#define Web_API_KEY "AIzaSyDGjBdm5emTTt3oWXALi1jSf_OtQAc5jAo"
#define DATABASE_URL "https://esp-project-cb07a-default-rtdb.asia-southeast1.firebasedatabase.app/"
#define USER_EMAIL "faiz.akbar.abdullah@gmail.com"
#define USER_PASS "1234567890y"
// --------------------------------------

// Prototipe
void processData(AsyncResult &aResult);

// Auth & Firebase objects
UserAuth user_auth(Web_API_KEY, USER_EMAIL, USER_PASS);
FirebaseApp app;
WiFiClientSecure ssl_client;
using AsyncClient = AsyncClientClass;
AsyncClient aClient(ssl_client);
RealtimeDatabase Database;

// Timer untuk pengiriman dan pembacaan
unsigned long lastSendTime = 0;
const unsigned long sendInterval = 10000;  // kirim tiap 10 detik
unsigned long lastGetTime = 0;
const unsigned long getInterval = 1000;    // baca lamp tiap 1 detik (atur sesuai kebutuhan)

// Data yang dikirim
int intValue = 0;
float floatValue = 0.01;
String stringValue = "";

void setup() {
  Serial.begin(115200);

  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  // Connect to Wi-Fi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println();
  Serial.print("Connected, IP: ");
  Serial.println(WiFi.localIP());

  // Konfigurasi SSL client (tidak memverifikasi sertifikat)
  ssl_client.setInsecure();
  ssl_client.setConnectionTimeout(1000);
  ssl_client.setHandshakeTimeout(5);

  // Inisialisasi Firebase (sesuai pattern awal)
  initializeApp(aClient, app, getAuth(user_auth), processData, "🔐 authTask");
  app.getApp<RealtimeDatabase>(Database);
  Database.url(DATABASE_URL);

  Serial.println("Firebase initialized.");
}

void loop() {
  // Proses async/auth internal
  app.loop();

  // Jika Firebase app sudah siap, lakukan pengiriman periodik
  if (app.ready()) {
    unsigned long now = millis();

    // --- KIRIM: string, int, float setiap sendInterval (async w/ callback) ---
    if (now - lastSendTime >= sendInterval) {
      lastSendTime = now;

      // kirim string
      stringValue = "value_" + String(now);
      Database.set<String>(aClient, "/test/string", stringValue, processData, "RTDB_Send_String");

      // kirim int
      Database.set<int>(aClient, "/test/int", intValue, processData, "RTDB_Send_Int");
      intValue++; // increment tiap pengiriman

      // kirim float
      floatValue = 0.01 + random(0, 100) / 100.0;
      Database.set<float>(aClient, "/test/float", floatValue, processData, "RTDB_Send_Float");

      Serial.println("Data send requests dispatched.");
    }

    // --- BACA: status lamp tiap getInterval (synchronous get) ---
    if (now - lastGetTime >= getInterval) {
      lastGetTime = now;

      // === IMPORTANT: get<T> here is the sync/await-style call that returns T ===
      // signature: Database.get<T>(aClient, path)
      // (this is why the previous code that passed a callback to get() failed).
      int ledState = Database.get<int>(aClient, "/Lamp/Light");
      // Note: if the get fails, the returned value could be default (e.g. 0). 
      // You can monitor errors via processData() when performing async ops, or
      // check error info using the library's debug/error APIs if needed.
      Serial.printf("Read /Lamp/Light -> %d\n", ledState);
      digitalWrite(LED_BUILTIN, ledState ? HIGH : LOW);
    }
  }

  // sedikit jeda agar loop tidak terlalu padat
  delay(10);
}

// Handler tunggal untuk semua event async dari FirebaseClient (dipakai oleh Database.set callbacks)
void processData(AsyncResult &aResult) {
  if (!aResult.isResult())
    return;

  if (aResult.isEvent()) {
    Serial.printf("Event task: %s, msg: %s, code: %d\n",
                  aResult.uid().c_str(),
                  aResult.eventLog().message().c_str(),
                  aResult.eventLog().code());
  }

  if (aResult.isDebug()) {
    Serial.printf("Debug task: %s, msg: %s\n", aResult.uid().c_str(), aResult.debug().c_str());
  }

  if (aResult.isError()) {
    Serial.printf("Error task: %s, msg: %s, code: %d\n",
                  aResult.uid().c_str(),
                  aResult.error().message().c_str(),
                  aResult.error().code());
  }

  if (aResult.available()) {
    Serial.printf("Task UID: %s\n", aResult.uid().c_str());
    Serial.printf("Data path: %s\n", aResult.dataPath().c_str());
    Serial.printf("Payload: %s\n", aResult.c_str());

    // contoh: log hasil send
    String uid = aResult.uid();
    if (uid == "RTDB_Send_String" || uid == "RTDB_Send_Int" || uid == "RTDB_Send_Float") {
      Serial.printf("Send task finished: %s -> %s\n", uid.c_str(), aResult.c_str());
    }
  }
}
