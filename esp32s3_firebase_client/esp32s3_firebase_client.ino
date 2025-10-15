/**
 * Created by K. Suwatchai (Mobizt)
 *
 * Email: k_suwatchai@hotmail.com
 *
 * Github: https://github.com/mobizt/Firebase-ESP-Client
 *
 * Copyright (c) 2023 mobizt
 *
 * This file is adapted for the ESP32-S3 platform.
 */

#include <Arduino.h>
#include <WiFi.h>
#include <FirebaseESP32.h>

// Include DHT sensor library
#include <DHT.h>

// Provide the token generation process info.
#include <addons/TokenHelper.h>

// Provide the RTDB payload printing info and other helper functions.
#include <addons/RTDBHelper.h>

/* 1. Define the WiFi credentials */
#define WIFI_SSID "INCODE"
#define WIFI_PASSWORD "12345678"

// For the following credentials, see examples/Authentications/SignInAsUser/EmailPassword/EmailPassword.ino

/* 2. Define the API Key */
#define API_KEY "AIzaSyDsrB4OYTn3suE0xSTBAVhMTJ9jYiGKRqs"

/* 3. Define the RTDB URL */
#define DATABASE_URL "esiot2025-25689-default-rtdb.asia-southeast1.firebasedatabase.app" //<databaseName>.firebaseio.com or <databaseName>.<region>.firebasedatabase.app

/* 4. Define the user Email and password that alreadey registerd or added in your project */
#define USER_EMAIL "esiot2025a@gmail.com"
#define USER_PASSWORD "12345678"

// --- Hardware Configuration ---
#define DHT_PIN 15        // Pin data sensor DHT11 terhubung ke GPIO5
#define LED_PIN 5        // Pin LED terhubung ke GPIO4
#define DHT_TYPE DHT22   // Tipe sensor adalah DHT11

// Initialize DHT sensor.
DHT dht(DHT_PIN, DHT_TYPE);

// Define Firebase Data object
FirebaseData fbdo;

FirebaseAuth auth;
FirebaseConfig config;

unsigned long sendDataPrevMillis = 0;
unsigned long readLedPrevMillis = 0;

void setup()
{

  Serial.begin(115200);

  // Initialize hardware
  pinMode(LED_PIN, OUTPUT);
  dht.begin();

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print(".");
    delay(300);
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
  fbdo.setBSSLBufferSize(4096 /* Rx buffer size in bytes from 512 - 16384 */, 1024 /* Tx buffer size in bytes from 512 - 16384 */);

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
  // https://github.com/mobizt/Firebase-ESP-Client#about-firebasedata-object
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

  // Firebase authentication handler, must be called repeatedly.
  if (Firebase.ready())
  {
    // --- Part 1: Send sensor data every 5 seconds ---
    if (millis() - sendDataPrevMillis > 5000)
    {
      sendDataPrevMillis = millis();

      // Read temperature and humidity data
      // Uncomment the following lines to use a real DHT sensor
      float h = dht.readHumidity();
      float t = dht.readTemperature();
      // float h = random(40, 50);
      // float t = random(24, 35);

      // Check if reading failed
      if (isnan(h) || isnan(t))
      {
        Serial.println(F("Failed to read from DHT sensor!"));
        return;
      }

      Serial.print(F("Humidity: "));
      Serial.print(h);
      Serial.print(F("%  Temperature: "));
      Serial.print(t);
      Serial.println(F("°C"));

      // Send temperature data to Firebase
      if (Firebase.setFloat(fbdo, "/esiot-db/sensor/suhu", t))
      {
        Serial.println("-> Temperature data sent successfully");
      }
      else
      {
        Serial.println("-> FAILED: " + fbdo.errorReason());
      }
      
      // Send humidity data to Firebase
      if (Firebase.setFloat(fbdo, "/esiot-db/sensor/kelembapan", h))
      {
        Serial.println("-> Humidity data sent successfully");
      }
      else
      {
        Serial.println("-> FAILED: " + fbdo.errorReason());
      }
      Serial.println("------------------------------------");
    }

    // --- Part 2: Read LED status every 1 second ---
    if (millis() - readLedPrevMillis > 1000)
    {
      readLedPrevMillis = millis();

      // Read value from path /esiot-db/kontrol/led
      if (Firebase.getInt(fbdo, "/esiot-db/kontrol/led"))
      {
        Serial.print("LED Status from Firebase: ");
        Serial.println(fbdo.to<int>());
        
        if (fbdo.to<int>() == 1)
        {
          digitalWrite(LED_PIN, HIGH); // Turn LED ON
          Serial.println("💡 LED Status ON ");
        }
        else
        {
          digitalWrite(LED_PIN, LOW); // Turn LED OFF
          Serial.println("☠ LED Status OFF ");
        }
      }
      else
      {
        Serial.println("-> Failed to read LED status: " + fbdo.errorReason());
      }
    }
  }
}