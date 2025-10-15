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
#define WIFI_SSID "INCODE" // Nama WiFi yang akan digunakan
#define WIFI_PASSWORD "12345678" // Password WiFi

/* 2. Define the API Key */
#define API_KEY "AIzaSyDsrB4OYTn3suE0xSTBAVhMTJ9jYiGKRqs" // API Key dari Firebase

/* 3. Define the RTDB URL */
#define DATABASE_URL "esiot2025-25689-default-rtdb.asia-southeast1.firebasedatabase.app" // URL database Firebase

/* 4. Define the user Email and password that alreadey registerd or added in your project */
#define USER_EMAIL "esiot2025a@gmail.com" // Email user Firebase
#define USER_PASSWORD "12345678" // Password user Firebase

// --- Hardware Configuration ---
#define DHT_PIN 15        // Pin data sensor DHT11 terhubung ke GPIO15
#define LED_PIN 5         // Pin LED terhubung ke GPIO5
#define DHT_TYPE DHT22    // Tipe sensor adalah DHT22

// Inisialisasi sensor DHT
DHT dht(DHT_PIN, DHT_TYPE);

// Membuat objek data untuk Firebase
FirebaseData fbdo;

FirebaseAuth auth;
FirebaseConfig config;

unsigned long sendDataPrevMillis = 0; // Variabel untuk menyimpan waktu pengiriman data terakhir
unsigned long readLedPrevMillis = 0;  // Variabel untuk menyimpan waktu pembacaan LED terakhir

void setup()
{

  Serial.begin(115200); // Inisialisasi komunikasi serial

  // Inisialisasi hardware
  pinMode(LED_PIN, OUTPUT); // Set pin LED sebagai output
  dht.begin(); // Mulai sensor DHT

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD); // Mulai koneksi WiFi
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print(".");
    delay(300);
  }
  Serial.println();
  Serial.print("Connected with IP: ");
  Serial.println(WiFi.localIP()); // Tampilkan alamat IP yang didapat
  Serial.println();

  Serial.printf("Firebase Client v%s\n\n", FIREBASE_CLIENT_VERSION);

  /* Assign the api key (required) */
  config.api_key = API_KEY; // Set API Key ke konfigurasi Firebase

  /* Assign the user sign in credentials */
  auth.user.email = USER_EMAIL; // Set email user ke konfigurasi Firebase
  auth.user.password = USER_PASSWORD; // Set password user ke konfigurasi Firebase

  /* Assign the RTDB URL (required) */
  config.database_url = DATABASE_URL; // Set URL database ke konfigurasi Firebase

  /* Assign the callback function for the long running token generation task */
  config.token_status_callback = tokenStatusCallback; // Callback untuk status token

  Firebase.reconnectNetwork(true); // Aktifkan auto reconnect WiFi

  // Set buffer SSL untuk komunikasi data besar
  fbdo.setBSSLBufferSize(4096, 1024);

  Firebase.begin(&config, &auth); // Mulai koneksi Firebase

  Firebase.setDoubleDigits(5); // Set digit desimal untuk data float
}

void loop()
{

  // Handler autentikasi Firebase, harus dipanggil berulang
  if (Firebase.ready())
  {
    // --- Bagian 1: Kirim data sensor setiap 5 detik ---
    if (millis() - sendDataPrevMillis > 5000)
    {
      sendDataPrevMillis = millis();

      // Baca data suhu dan kelembapan dari sensor DHT
      float h = dht.readHumidity();
      float t = dht.readTemperature();

      // Cek jika pembacaan gagal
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

      // Kirim data suhu ke Firebase
      if (Firebase.setFloat(fbdo, "/esiot-db/sensor/suhu", t))
      {
        Serial.println("-> Temperature data sent successfully");
      }
      else
      {
        Serial.println("-> FAILED: " + fbdo.errorReason());
      }
      
      // Kirim data kelembapan ke Firebase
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

    // --- Bagian 2: Baca status LED setiap 1 detik ---
    if (millis() - readLedPrevMillis > 1000)
    {
      readLedPrevMillis = millis();

      // Baca nilai dari path /esiot-db/kontrol/led di Firebase
      if (Firebase.getInt(fbdo, "/esiot-db/kontrol/led"))
      {
        Serial.print("LED Status from Firebase: ");
        Serial.println(fbdo.to<int>());
        
        if (fbdo.to<int>() == 1)
        {
          digitalWrite(LED_PIN, HIGH); // Nyalakan LED
          Serial.println("💡 LED Status ON ");
        }
        else
        {
          digitalWrite(LED_PIN, LOW); // Matikan LED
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