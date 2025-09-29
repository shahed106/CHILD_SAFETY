#include <WiFi.h>
#include <BluetoothSerial.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

// ------------------- ESP32 Internal Bluetooth -------------------
BluetoothSerial SerialBT;

// ------------------- WiFi Client Secure -------------------
WiFiClientSecure client;

// ------------------- WiFi -------------------
const char* ssid = "Tushar";
const char* password = "12345678";

// ------------------- Telegram -------------------
const char* botToken = "8481907472:AAFfWh8_okjKpVJPmY6yC85P4NSM5LYStOY";
const char* chatID = "7143533012";

// Use HTTPClient for better reliability
HTTPClient http;

// Message throttle and retry
unsigned long lastTelegramTime = 0;
const unsigned long telegramInterval = 5000; // Increase to 5 seconds

// Retry mechanism
const int maxRetries = 3;
unsigned long retryDelay = 1000; // Start with 1 second

// ------------------- Pins -------------------
const int buzzerPin = 15;
const int ledPin = 2;
const int buttonPin = 4;

// ------------------- Flags -------------------
bool btConnected = false;
bool btAlertActive = false;
bool buttonAlertActive = false;
bool wifiConnected = false;

// ------------------- Timers -------------------
unsigned long lastButtonPressTime = 0;
const unsigned long buttonDebounceDelay = 200;

unsigned long previousLedMillis = 0;
bool ledState = false;

unsigned long alertStartTime = 0;
const unsigned long alertDuration = 15000; // 15 seconds alert

unsigned long lastWiFiReconnectAttempt = 0;
const unsigned long wifiReconnectInterval = 10000; // 10 seconds

// ------------------- Send Telegram Message with Retry -------------------
bool sendTelegramMessage(const char* message) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("❌ WiFi not connected for Telegram");
        return false;
    }
    
    if (millis() - lastTelegramTime < telegramInterval) {
        return false; // throttle
    }

    for (int attempt = 1; attempt <= maxRetries; attempt++) {
        Serial.printf("📤 Telegram attempt %d/%d: %s\n", attempt, maxRetries, message);
        
        // Setup secure client
        client.setInsecure(); // For testing - use proper certificate in production
        
        String url = "https://api.telegram.org/bot" + String(botToken) + "/sendMessage";
        String payload = "chat_id=" + String(chatID) + "&text=" + String(message);

        HTTPClient https;
        https.begin(client, url);
        https.addHeader("Content-Type", "application/x-www-form-urlencoded");
        https.setTimeout(10000); // 10 second timeout
        
        int httpCode = https.POST(payload);
        
        if (httpCode > 0) {
            if (httpCode == HTTP_CODE_OK || httpCode == 200) {
                String response = https.getString();
                Serial.println("✅ Telegram sent successfully!");
                lastTelegramTime = millis();
                https.end();
                return true;
            } else {
                Serial.printf("❌ Telegram HTTP error: %d\n", httpCode);
                String response = https.getString();
                Serial.println("Response: " + response);
            }
        } else {
            Serial.printf("❌ Telegram connection failed: %s\n", https.errorToString(httpCode).c_str());
        }
        
        https.end();
        
        // Wait before retry (exponential backoff)
        if (attempt < maxRetries) {
            unsigned long currentDelay = retryDelay * attempt;
            Serial.printf("⏳ Retrying in %lu ms...\n", currentDelay);
            delay(currentDelay);
        }
    }
    
    Serial.printf("❌ Telegram failed after %d attempts: %s\n", maxRetries, message);
    return false;
}

// ------------------- WiFi Connect -------------------
void connectToWiFi() {
    if (WiFi.status() == WL_CONNECTED) return;
    
    Serial.println("Connecting to WiFi...");
    WiFi.disconnect(true);
    delay(1000);
    WiFi.begin(ssid, password);
    
    unsigned long startAttempt = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 15000) {
        delay(500);
        Serial.print(".");
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\n✅ WiFi connected!");
        Serial.print("IP: "); Serial.println(WiFi.localIP());
        sendTelegramMessage("✅ ESP32 Security System: WiFi connected!");
    } else {
        Serial.println("\n❌ WiFi connection failed!");
    }
}

// ------------------- Setup -------------------
void setup() {
    Serial.begin(115200);

    pinMode(buzzerPin, OUTPUT);
    pinMode(ledPin, OUTPUT);
    pinMode(buttonPin, INPUT_PULLUP);

    digitalWrite(buzzerPin, LOW);
    digitalWrite(ledPin, LOW);

    connectToWiFi();

    if (!SerialBT.begin("ESP32-Security")) {
        Serial.println("❌ Bluetooth init failed!");
    } else {
        Serial.println("📡 Bluetooth ready, waiting for connection...");
    }
}

// ------------------- Loop -------------------
void loop() {
    unsigned long now = millis();

    // --- WiFi reconnect ---
    if (WiFi.status() != WL_CONNECTED) {
        if (now - lastWiFiReconnectAttempt >= wifiReconnectInterval) {
            lastWiFiReconnectAttempt = now;
            connectToWiFi();
        }
    }

    // --- Bluetooth check ---
    if (SerialBT.hasClient()) {
        if (!btConnected) {
            btConnected = true;
            btAlertActive = false;
            Serial.println("✅ Bluetooth connected!");
            digitalWrite(ledPin, HIGH);
            sendTelegramMessage("📱 Bluetooth connected!");
        }
    } else {
        if (btConnected) {
            btConnected = false;
            btAlertActive = true;
            alertStartTime = now;
            Serial.println("❌ Bluetooth disconnected!");
            Serial.println("🚨 Buzzer ON (Bluetooth disconnected)");
            sendTelegramMessage("❌ Bluetooth disconnected! Alert activated!");
        }
    }

    // --- Button check ---
    if (digitalRead(buttonPin) == LOW) {
        if (now - lastButtonPressTime > buttonDebounceDelay) {
            buttonAlertActive = true;
            alertStartTime = now;
            lastButtonPressTime = now;
            Serial.println("🚨 Button pressed! Buzzer ON");
            sendTelegramMessage("🚨 Emergency button pressed! Alert activated!");
        }
    }

    // --- Handle Alerts ---
    bool alertActive = btAlertActive || buttonAlertActive;
    if (alertActive) {
        if (now - previousLedMillis >= 200) {
            previousLedMillis = now;
            ledState = !ledState;
            digitalWrite(ledPin, ledState ? HIGH : LOW);
        }
        tone(buzzerPin, 3000);
        if (now - alertStartTime > alertDuration) {
            btAlertActive = false;
            buttonAlertActive = false;
            Serial.println("✅ Alert cleared");
            sendTelegramMessage("✅ Alert cleared after 15 seconds.");
        }
    } else {
        noTone(buzzerPin);
        digitalWrite(ledPin, btConnected ? HIGH : LOW);
    }

    delay(50);
}