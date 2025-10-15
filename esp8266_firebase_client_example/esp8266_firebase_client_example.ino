/**
 * Created by K. Suwatchai (Mobizt)
 *
 * Email: k_suwatchai@hotmail.com
 *
 * Github: https://github.com/mobizt/Firebase-ESP8266
 *
 * Copyright (c) 2023 mobizt
 *
 */

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <FirebaseESP8266.h>

// Provide the token generation process info.
#include <addons/TokenHelper.h>

// Provide the RTDB payload printing info and other helper functions.
#include <addons/RTDBHelper.h>

/* 1. Define the WiFi credentials */
#define WIFI_SSID "sehatmu2"
#define WIFI_PASSWORD "12345678"

// For the following credentials, see examples/Authentications/SignInAsUser/EmailPassword/EmailPassword.ino

/* 2. Define the API Key */
#define API_KEY "AIzaSyC_ax5K-bWh6ioE4YUZRUn8IRWK4ORLlEk"

/* 3. Define the RTDB URL */
#define DATABASE_URL "iot20253-2b-default-rtdb.asia-southeast1.firebasedatabase.app" //<databaseName>.firebaseio.com or <databaseName>.<region>.firebasedatabase.app

/* 4. Define the user Email and password that alreadey registerd or added in your project */
#define USER_EMAIL "iot20253@gmail.com"
#define USER_PASSWORD "12345678"

// Define Firebase Data object
FirebaseData fbdo;

FirebaseAuth auth;
FirebaseConfig config;

unsigned long sendDataPrevMillis = 0;
unsigned long readLedPrevMillis = 0;

unsigned long count = 0;

#if defined(ARDUINO_RASPBERRY_PI_PICO_W)
WiFiMulti multi;
#endif

// --- 3. Konfigurasi Perangkat Keras (Hardware) ---
#define DHT_PIN D5       // Pin data sensor DHT11 terhubung ke D5
#define LED_PIN 4       // Pin LED terhubung ke D2
#define DHT_TYPE DHT11   // Tipe sensor adalah DHT11


void setup()
{

  Serial.begin(115200);

#if defined(ARDUINO_RASPBERRY_PI_PICO_W)
  multi.addAP(WIFI_SSID, WIFI_PASSWORD);
  multi.run();
#else
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
#endif

  Serial.print("Connecting to Wi-Fi");
  unsigned long ms = millis();
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print(".");
    delay(300);
#if defined(ARDUINO_RASPBERRY_PI_PICO_W)
    if (millis() - ms > 10000)
      break;
#endif
  }
  Serial.println();
  Serial.print("Connected with IP: ");
  Serial.println(WiFi.localIP());
  Serial.println();

  Serial.printf("Firebase Client v%s\n\n", FIREBASE_CLIENT_VERSION);

  /* Assign the api key (required) */
  config.api_key = API_KEY;

  /* Assign the user sign in credentials */
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;

  /* Assign the RTDB URL (required) */
  config.database_url = DATABASE_URL;

  /* Assign the callback function for the long running token generation task */
  config.token_status_callback = tokenStatusCallback; // see addons/TokenHelper.h

  // Comment or pass false value when WiFi reconnection will control by your code or third party library e.g. WiFiManager
  Firebase.reconnectNetwork(true);

  // Since v4.4.x, BearSSL engine was used, the SSL buffer need to be set.
  // Large data transmission may require larger RX buffer, otherwise connection issue or data read time out can be occurred.
  fbdo.setBSSLBufferSize(4096 /* Rx buffer size in bytes from 512 - 16384 /, 1024 / Tx buffer size in bytes from 512 - 16384 */);

  // The WiFi credentials are required for Pico W
  // due to it does not have reconnect feature.
#if defined(ARDUINO_RASPBERRY_PI_PICO_W)
  config.wifi.clearAP();
  config.wifi.addAP(WIFI_SSID, WIFI_PASSWORD);
#endif

  // Or use legacy authenticate method
  // config.database_url = DATABASE_URL;
  // config.signer.tokens.legacy_token = "<database secret>";

  // To connect without auth in Test Mode, see Authentications/TestMode/TestMode.ino

  //////////////////////////////////////////////////////////////////////////////////////////////
  // Please make sure the device free Heap is not lower than 80 k for ESP32 and 10 k for ESP8266,
  // otherwise the SSL connection will fail.
  //////////////////////////////////////////////////////////////////////////////////////////////

  Firebase.begin(&config, &auth);

  Firebase.setDoubleDigits(5);

  // You can use TCP KeepAlive in FirebaseData object and tracking the server connection status, please read this for detail.
  // https://github.com/mobizt/Firebase-ESP8266#about-firebasedata-object
  // fbdo.keepAlive(5, 5, 1);

  /** Timeout options.

  //Network reconnect timeout (interval) in ms (10 sec - 5 min) when network or WiFi disconnected.
  config.timeout.networkReconnect = 10 * 1000;

  //Socket connection and SSL handshake timeout in ms (1 sec - 1 min).
  config.timeout.socketConnection = 10 * 1000;

  //Server response read timeout in ms (1 sec - 1 min).
  config.timeout.serverResponse = 10 * 1000;

  //RTDB Stream keep-alive timeout in ms (20 sec - 2 min) when no server's keep-alive event data received.
  config.timeout.rtdbKeepAlive = 45 * 1000;

  //RTDB Stream reconnect timeout (interval) in ms (1 sec - 1 min) when RTDB Stream closed and want to resume.
  config.timeout.rtdbStreamReconnect = 1 * 1000;

  //RTDB Stream error notification timeout (interval) in ms (3 sec - 30 sec). It determines how often the readStream
  //will return false (error) when it called repeatedly in loop.
  config.timeout.rtdbStreamError = 3 * 1000;

  Note:
  The function that starting the new TCP session i.e. first time server connection or previous session was closed, the function won't exit until the
  time of config.timeout.socketConnection.

  You can also set the TCP data sending retry with
  config.tcp_data_sending_retry = 1;

  */
}

void loop()
{

  // Handler untuk otentikasi Firebase, harus dipanggil berulang kali
  if (Firebase.ready())
  {
    // --- Bagian 1: Mengirim data sensor setiap 5 detik ---
    if (millis() - sendDataPrevMillis > 5000)
    {
      sendDataPrevMillis = millis();

      // Baca data suhu dan kelembapan
      float h = random(40,50);//dht.readHumidity();
      float t = random(24,35); //dht.readTemperature();

      // Cek jika pembacaan gagal
      if (isnan(h) || isnan(t))
      {
        Serial.println(F("Gagal membaca dari sensor DHT!"));
        return;
      }

      Serial.print(F("Kelembapan: "));
      Serial.print(h);
      Serial.print(F("%  Suhu: "));
      Serial.print(t);
      Serial.println(F("°C"));

      // Kirim data suhu ke Firebase
      if (Firebase.setFloat(fbdo, "/esiot-db/sensor/suhu", t))
      {
        Serial.println("-> Data suhu berhasil dikirim");
      }
      else
      {
        Serial.println("-> GAGAL: " + fbdo.errorReason());
      }
      
      // Kirim data kelembapan ke Firebase
      if (Firebase.setFloat(fbdo, "/esiot-db/sensor/kelembapan", h))
      {
        Serial.println("-> Data kelembapan berhasil dikirim");
      }
      else
      {
        Serial.println("-> GAGAL: " + fbdo.errorReason());
      }
      Serial.println("------------------------------------");
    }

    // --- Bagian 2: Membaca status LED setiap 1 detik ---
    if (millis() - readLedPrevMillis > 1000)
    {
      readLedPrevMillis = millis();

      // Baca nilai dari path /esiot-db/led
      if (Firebase.getInt(fbdo, "/esiot-db/kontrol/led"))
      {
        Serial.print("Status LED dari Firebase: ");
        Serial.println(fbdo.to<int>());
        
        if (fbdo.to<int>() == 1)
        {
          digitalWrite(LED_PIN, HIGH); // Nyalakan LED
          Serial.println("💡 Status LED Menyala ");
        }
        else
        {
          digitalWrite(LED_PIN, LOW); // Matikan LED
          Serial.println("☠ Status LED Mati ");
        }
      }
      else
      {
        Serial.println("-> Gagal membaca status LED: " + fbdo.errorReason());
      }
    }
  }
}


 */