#include <WiFi.h>
#include <BluetoothSerial.h>
#include <HTTPClient.h>
#include <Wire.h>
// #include <ArduinoJson.h> // Not needed - using manual JSON

// ------------------- ESP32 Internal Bluetooth -------------------
BluetoothSerial SerialBT;

// ------------------- MPU6050 Motion Sensor -------------------
const int MPU = 0x68;
float AccX, AccY, AccZ;
float GyroX, GyroY, GyroZ;
bool isCalibrated = false;
float baseAccX, baseAccY, baseAccZ;

// Motion detection variables
unsigned long lastMovementTime = 0;
const unsigned long noMovementDelay = 30000; // 30 seconds
bool noMovementAlertSent = false;
bool isMoving = false; // Added missing declaration
unsigned long lastMotionAlert = 0; // Added missing declaration

// ------------------- WiFi -------------------
const char* ssid = "Tushar";
const char* password = "12345678";

// ------------------- Backend Server -------------------
const char* serverURL = "http://10.56.227.227:8000"; // Change this to your computer's IP
String serverIP = "10.56.227.227"; // Your computer's local IP address
const int serverPort = 8000;

// Use HTTPClient for API calls
HTTPClient http;

// ------------------- Pins -------------------
const int buzzerPin = 15;
const int ledPin = 2;
const int buttonPin = 4;

// ------------------- Flags -------------------
bool btConnected = false;
bool btAlertActive = false;
bool buttonAlertActive = false;
bool wifiConnected = false;
bool serverConnected = false;

// ------------------- Timers -------------------
unsigned long lastButtonPressTime = 0;
const unsigned long buttonDebounceDelay = 200;

unsigned long previousLedMillis = 0;
bool ledState = false;

unsigned long alertStartTime = 0;
const unsigned long alertDuration = 15000; // 15 seconds alert

unsigned long lastWiFiReconnectAttempt = 0;
const unsigned long wifiReconnectInterval = 10000; // 10 seconds

unsigned long lastHeartbeat = 0;
const unsigned long heartbeatInterval = 30000; // 30 seconds

unsigned long lastMotionUpdate = 0;
const unsigned long motionUpdateInterval = 10000; // 10 seconds for motion status

// ------------------- Send Data to Backend Server -------------------
bool sendToBackend(String endpoint, String jsonData) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("❌ WiFi not connected for backend");
        return false;
    }

    String url = "http://" + serverIP + ":" + String(serverPort) + endpoint;
    
    http.begin(url);
    http.addHeader("Content-Type", "application/json");
    http.setTimeout(10000); // 10 second timeout
    
    Serial.println("📤 Sending to backend: " + url);
    Serial.println("📦 Data: " + jsonData);
    
    int httpCode = http.POST(jsonData);
    
    if (httpCode > 0) {
        if (httpCode == HTTP_CODE_OK || httpCode == 200) {
            String response = http.getString();
            Serial.println("✅ Backend response: " + response);
            http.end();
            serverConnected = true;
            return true;
        } else {
            Serial.printf("❌ Backend HTTP error: %d\n", httpCode);
            String response = http.getString();
            Serial.println("Response: " + response);
        }
    } else {
        Serial.printf("❌ Backend connection failed: %s\n", http.errorToString(httpCode).c_str());
        serverConnected = false;
    }
    
    http.end();
    return false;
}

// Send WiFi status
bool sendWiFiStatus(bool connected, String ip = "") {
    String jsonString = "{";
    jsonString += "\"connected\":" + String(connected ? "true" : "false");
    if (ip.length() > 0) {
        jsonString += ",\"ip\":\"" + ip + "\"";
    }
    jsonString += "}";
    
    return sendToBackend("/api/wifi", jsonString);
}

// Send Bluetooth status
bool sendBluetoothStatus(bool connected) {
    String jsonString = "{";
    jsonString += "\"connected\":" + String(connected ? "true" : "false");
    jsonString += "}";
    
    return sendToBackend("/api/bluetooth", jsonString);
}

// Send Button press
bool sendButtonPress(bool pressed) {
    String jsonString = "{";
    jsonString += "\"pressed\":" + String(pressed ? "true" : "false");
    jsonString += "}";
    
    return sendToBackend("/api/button", jsonString);
}

// Send Motion alert
bool sendMotionAlert(bool hasMovement, bool isAlert = false) {
    String jsonString = "{";
    jsonString += "\"moving\":" + String(hasMovement ? "true" : "false");
    jsonString += ",\"noMovementAlert\":" + String(isAlert ? "true" : "false");
    jsonString += ",\"timestamp\":" + String(millis());
    jsonString += ",\"message\":\"" + String(isAlert ? "Child motion alert - no movement for 30+ seconds" : "Child motion status update") + "\"";
    jsonString += "}";
    
    return sendToBackend("/api/motion", jsonString);
}

// ------------------- MPU6050 Functions -------------------
void initializeMPU6050() {
    Wire.begin();
    Wire.beginTransmission(MPU);
    Wire.write(0x6B);
    Wire.write(0x00);
    Wire.endTransmission(true);
    Serial.println("👶 MPU6050 Motion Sensor initialized");
}

void readSensorData() {
    // Read accelerometer
    Wire.beginTransmission(MPU);
    Wire.write(0x3B);
    Wire.endTransmission(false);
    Wire.requestFrom(MPU, 6, true);
    AccX = (Wire.read() << 8 | Wire.read()) / 16384.0;
    AccY = (Wire.read() << 8 | Wire.read()) / 16384.0;
    AccZ = (Wire.read() << 8 | Wire.read()) / 16384.0;
}

void calibrateSensor() {
    Serial.println("👶 Calibrating motion sensor... Keep child STILL!");
    delay(2000);
    
    // Take multiple readings for base position
    baseAccX = 0; baseAccY = 0; baseAccZ = 0;
    
    for (int i = 0; i < 10; i++) {
        readSensorData();
        baseAccX += AccX;
        baseAccY += AccY;
        baseAccZ += AccZ;
        delay(100);
    }
    
    baseAccX /= 10;
    baseAccY /= 10;
    baseAccZ /= 10;
    
    isCalibrated = true;
    lastMovementTime = millis();
    Serial.println("✅ Motion sensor calibrated for child safety!");
    Serial.println("👀 Now monitoring child movement...");
}

bool isMoved() {
    // Calculate difference from base position
    float diffX = abs(AccX - baseAccX);
    float diffY = abs(AccY - baseAccY);
    float diffZ = abs(AccZ - baseAccZ);
    
    // If any axis has significant change, child is moving
    if (diffX > 0.4 || diffY > 0.4 || diffZ > 0.4) {
        return true;
    }
    return false;
}

void checkMotionSensor() {
    if (!isCalibrated) return;
    
    readSensorData();
    
    if (isMoved()) {
        lastMovementTime = millis();
        if (noMovementAlertSent) {
            // Child started moving again
            Serial.println("👶 Child is moving again!");
            noMovementAlertSent = false;
        }
    } else {
        // Check if no movement for 30 seconds
        if ((millis() - lastMovementTime >= noMovementDelay) && !noMovementAlertSent) {
            Serial.println("⚠️ ALERT: Child has no movement for 30 seconds!");
            sendMotionAlert(false);
            noMovementAlertSent = true;
        }
    }
}

// Send Heartbeat
bool sendHeartbeat() {
    String jsonString = "{";
    jsonString += "\"timestamp\":" + String(millis());
    jsonString += ",\"wifi_connected\":" + String((WiFi.status() == WL_CONNECTED) ? "true" : "false");
    jsonString += ",\"bluetooth_connected\":" + String(btConnected ? "true" : "false");
    jsonString += ",\"has_movement\":" + String(!noMovementAlertSent ? "true" : "false");
    jsonString += "}";
    
    return sendToBackend("/api/heartbeat", jsonString);
}

// ------------------- WiFi Connect -------------------
void connectToWiFi() {
    if (WiFi.status() == WL_CONNECTED) return;
    
    Serial.println("🌐 Connecting to WiFi...");
    WiFi.disconnect(true);
    delay(1000);
    WiFi.begin(ssid, password);
    
    unsigned long startAttempt = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 15000) {
        delay(500);
        Serial.print(".");
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        wifiConnected = true;
        String ip = WiFi.localIP().toString();
        Serial.println("\n✅ WiFi connected!");
        Serial.print("📍 IP: "); Serial.println(ip);
        
        // Send WiFi status to backend
        sendWiFiStatus(true, ip);
        
        // Update server IP if needed (for auto-detection)
        // You can implement IP scanning here if needed
        
    } else {
        wifiConnected = false;
        Serial.println("\n❌ WiFi connection failed!");
        sendWiFiStatus(false);
    }
}

// ------------------- Setup -------------------
void setup() {
    Serial.begin(115200);
    Serial.println("👶 ESP32 Child Safety Monitoring System");
    Serial.println("==========================================");

    pinMode(buzzerPin, OUTPUT);
    pinMode(ledPin, OUTPUT);
    pinMode(buttonPin, INPUT_PULLUP);

    digitalWrite(buzzerPin, LOW);
    digitalWrite(ledPin, LOW);

    // Initialize MPU6050 Motion Sensor
    initializeMPU6050();
    delay(1000);
    
    // Auto-calibrate motion sensor
    calibrateSensor();

    // Connect to WiFi first
    connectToWiFi();

    // Initialize Bluetooth for child safety tracking
    if (!SerialBT.begin("Child-Safety-Tracker")) {
        Serial.println("❌ Child tracker Bluetooth init failed!");
    } else {
        Serial.println("📱 Child Safety Bluetooth ready: Child-Safety-Tracker");
        Serial.println("📱 Waiting for parent's phone connection...");
    }
    
    Serial.println("🏠 Backend Server: " + String(serverURL));
    Serial.println("⚡ System ready!");
}

// ------------------- Loop -------------------
void loop() {
    unsigned long now = millis();

    // --- WiFi reconnect ---
    if (WiFi.status() != WL_CONNECTED) {
        wifiConnected = false;
        if (now - lastWiFiReconnectAttempt >= wifiReconnectInterval) {
            lastWiFiReconnectAttempt = now;
            connectToWiFi();
        }
    }

    // --- Heartbeat to backend ---
    if (wifiConnected && (now - lastHeartbeat >= heartbeatInterval)) {
        lastHeartbeat = now;
        if (sendHeartbeat()) {
            Serial.println("💓 Heartbeat sent to backend");
        }
    }

    // --- Child Motion Detection ---
    bool moved = isMoved();
    if (moved) {
        lastMovementTime = now;
        if (!isMoving) {
            isMoving = true;
            Serial.println("👶 Child is moving - motion detected");
            // Send immediate motion update
            if (wifiConnected) {
                sendMotionAlert(true, false); // Moving, no alert
            }
        }
    } else {
        if (isMoving && (now - lastMovementTime > 2000)) { // 2 seconds of no movement to confirm stop
            isMoving = false;
            Serial.println("😴 Child has stopped moving");
            // Send immediate motion update
            if (wifiConnected) {
                sendMotionAlert(false, false); // Not moving, no alert
            }
        }
        
        // Check for prolonged no movement (30 seconds)
        if ((now - lastMovementTime > 30000) && (now - lastMotionAlert > 60000)) { // Alert every minute max
            lastMotionAlert = now;
            Serial.println("🚨 ALERT: Child has not moved for 30+ seconds!");
            if (wifiConnected) {
                sendMotionAlert(false, true); // No movement, alert = true
            }
        }
    }
    
    // --- Periodic Motion Status Update ---
    if (wifiConnected && (now - lastMotionUpdate >= motionUpdateInterval)) {
        lastMotionUpdate = now;
        sendMotionAlert(isMoving, false); // Send current motion status
    }

    // --- Bluetooth check ---
    if (SerialBT.hasClient()) {
        if (!btConnected) {
            btConnected = true;
            btAlertActive = false;
            Serial.println("📱 Child is within Bluetooth range");
            digitalWrite(ledPin, HIGH);
            
            // Send to backend instead of direct Telegram
            sendBluetoothStatus(true);
        }
    } else {
        if (btConnected) {
            btConnected = false;
            btAlertActive = true;
            alertStartTime = now;
            Serial.println("⚠️ ALERT: Child has gone out of Bluetooth range!");
            Serial.println("🚨 CHILD SAFETY ALERT: Child may be out of safe range!");
            
            // Send to backend instead of direct Telegram
            sendBluetoothStatus(false);
        }
    }

    // --- Button check ---
    if (digitalRead(buttonPin) == LOW) {
        if (now - lastButtonPressTime > buttonDebounceDelay) {
            buttonAlertActive = true;
            alertStartTime = now;
            lastButtonPressTime = now;
            Serial.println("🆘 EMERGENCY: Child emergency button pressed!");
            Serial.println("🚨 Emergency alert activated!");
            
            // Send to backend instead of direct Telegram
            sendButtonPress(true);
        }
    }

    // --- Handle Alerts ---
    bool alertActive = btAlertActive || buttonAlertActive;
    if (alertActive) {
        // Blinking LED during alert
        if (now - previousLedMillis >= 200) {
            previousLedMillis = now;
            ledState = !ledState;
            digitalWrite(ledPin, ledState ? HIGH : LOW);
        }
        
        // Buzzer sound
        tone(buzzerPin, 3000);
        
        // Auto-clear alert after duration
        if (now - alertStartTime > alertDuration) {
            btAlertActive = false;
            buttonAlertActive = false;
            Serial.println("✅ Alert cleared automatically");
            
            // Note: Backend will handle the clear notification
        }
    } else {
        noTone(buzzerPin);
        digitalWrite(ledPin, btConnected ? HIGH : LOW);
    }

    delay(50);
}

// ------------------- Helper Functions -------------------
void printSystemStatus() {
    Serial.println("\n📊 SYSTEM STATUS:");
    Serial.println("==================");
    Serial.printf("WiFi: %s\n", wifiConnected ? "✅ Connected" : "❌ Disconnected");
    if (wifiConnected) {
        Serial.printf("IP: %s\n", WiFi.localIP().toString().c_str());
    }
    Serial.printf("Backend: %s\n", serverConnected ? "✅ Connected" : "❌ Disconnected");
    Serial.printf("Bluetooth: %s\n", btConnected ? "✅ Connected" : "❌ Disconnected");
    Serial.printf("Alert: %s\n", (btAlertActive || buttonAlertActive) ? "🚨 ACTIVE" : "✅ Clear");
    Serial.println("==================\n");
}