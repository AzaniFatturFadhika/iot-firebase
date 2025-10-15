// Untuk ESP32, sertakan FirebaseESP32.h
#include <FirebaseESP32.h> // Pastikan Anda telah menginstal pustaka "Firebase ESP Client" by Mobizt
#include <WiFi.h>
#include <DHT.h> // Pustaka ini kompatibel dengan ESP32

// Tambahkan header untuk proses token
#include <addons/TokenHelper.h>

// 1. Ganti dengan kredensial WiFi Anda
#define WIFI_SSID "AWORKPLUS"
#define WIFI_PASSWORD "12345678"

// Konfigurasi IP Statis (sesuaikan dengan jaringan Anda)
IPAddress staticIP(192, 168, 137, 188); // Alamat IP yang diinginkan untuk ESP32
IPAddress gateway(192, 168, 137, 1);    // Alamat IP Gateway/Router Anda
IPAddress subnet(255, 255, 255, 0);   // Subnet Mask jaringan Anda
IPAddress primaryDNS(8, 8, 8, 8);     // DNS Server (misal: Google DNS)
IPAddress secondaryDNS(8, 8, 4, 4);   // DNS Server sekunder (opsional)

// 2. Ganti dengan kredensial Firebase Project Anda
#define API_KEY "AIzaSyDsrB4OYTn3suE0xSTBAVhMTJ9jYiGKRqs" // Dapatkan dari Project Settings > General > Web API Key
#define DATABASE_URL "esiot2025-25689-default-rtdb.asia-southeast1.firebasedatabase.app" // URL Realtime Database Anda

// 3. Ganti dengan kredensial pengguna yang sudah terdaftar di Firebase Authentication
#define USER_EMAIL "esiot2025a@gmail.com"
#define USER_PASSWORD "12345678"


// --- Perubahan untuk ESP32 ---
// Gunakan nomor GPIO secara langsung. Sesuaikan dengan pin yang Anda gunakan di papan ESP32-S3 Anda.
const int DHTPIN = 15; // Hubungkan pin Data DHT ke GPIO 15
const int led = 4;     // Hubungkan LED ke GPIO 4

#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// Definisikan objek untuk pustaka Firebase-ESP-Client
FirebaseConfig config;
FirebaseAuth auth;
FirebaseData fbdo; // Firebase Data Object, kita bisa gunakan satu objek untuk semua operasi

// Objek FirebaseJson untuk menggabungkan data sensor
FirebaseJson sensorJson;

void setup()
{
  Serial.begin(115200); // ESP32 dapat menggunakan baud rate yang lebih tinggi

  dht.begin();
  pinMode(led, OUTPUT);

  // Konfigurasi IP statis sebelum memulai WiFi
  if (!WiFi.config(staticIP, gateway, subnet, primaryDNS, secondaryDNS)) {
    Serial.println("Gagal mengkonfigurasi IP statis");
  }

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Menghubungkan ke Wi-Fi");
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print(".");
    delay(300);
  }
  Serial.println();
  Serial.print("Terhubung dengan IP: ");
  Serial.println(WiFi.localIP());
  Serial.println();

  Serial.printf("Firebase Client v%s\n\n", FIREBASE_CLIENT_VERSION);

  /* Tetapkan API Key */
  config.api_key = API_KEY;

  /* Tetapkan kredensial pengguna */
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;

  /* Tetapkan URL Realtime Database */
  config.database_url = DATABASE_URL;

  /* Tetapkan callback function untuk proses pembuatan token */
  config.token_status_callback = tokenStatusCallback; // Lihat di addons/TokenHelper.h

  /* Inisialisasi Firebase dengan config dan auth */
  Firebase.begin(&config, &auth);
  Firebase.reconnectNetwork(true); // Atur agar Firebase otomatis menyambung ulang WiFi jika terputus
}

void sendSensorData() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  // Periksa apakah ada pembacaan yang gagal dan keluar lebih awal (untuk mencoba lagi).
  if (isnan(h) || isnan(t)) {
    Serial.println(F("Gagal membaca dari sensor DHT!"));
    return;
  }

  Serial.print(F("Kelembapan: "));
  Serial.print(h);
  Serial.print(F(" %\tSuhu: "));
  Serial.print(t);
  Serial.println(F(" °C"));

  // Path dasar untuk data pengguna saat ini
  String userPath = "/data/" + String(auth.token.uid.c_str());

  // 1. Siapkan data dalam format JSON
  sensorJson.set("suhu", t);
  sensorJson.set("kelembapan", h);
  // Tambahkan timestamp server untuk mengetahui kapan data diterima
  sensorJson.set("timestamp/.sv", "timestamp");

  // 2. Kirim seluruh objek JSON dalam satu operasi
  Serial.printf("Mengirim data sensor ke %s ... ", userPath.c_str());
  if (Firebase.setJSON(fbdo, userPath.c_str(), sensorJson))
  {
    Serial.println("BERHASIL.");
  }
  else
  {
    Serial.println("GAGAL: " + fbdo.errorReason());
  }
}

void loop() {
  // Pastikan Firebase siap (terhubung & terotentikasi) sebelum melakukan operasi
  if (Firebase.ready()) {
    sendSensorData();
    
    String ledPath = "/data/" + String(auth.token.uid.c_str()) + "/led";
    if (Firebase.getInt(fbdo, ledPath.c_str())) {
      Serial.println("Status LED dari Firebase: " + fbdo.stringData());
      digitalWrite(led, fbdo.intData() == 1 ? HIGH : LOW);
    }
    
    delay(5000); // Beri jeda 5 detik antar siklus
  }
}
