# 🛡️ ESP32 Security System with Backend Integration

A complete IoT security system with ESP32, Node.js backend, real-time frontend, and Telegram notifications.

## 🏗️ System Architecture

```
ESP32 (Arduino) → Backend Server (Node.js) → Frontend (HTML) + Telegram Bot
```

## 📋 Features

- **ESP32 Arduino**: WiFi connectivity, Bluetooth monitoring, Emergency button
- **Backend Server**: Node.js with Express, WebSocket, Telegram integration
- **Frontend Dashboard**: Real-time updates, responsive design, activity logs
- **Telegram Notifications**: Instant alerts for security events

## 🚀 Quick Setup

### 1. Install Dependencies

```bash
# Navigate to project directory
cd C:\Users\Shahed\Downloads\MMA

# Install Node.js dependencies
npm install
```

### 2. Configure Server

1. **Update server IP in Arduino code**:
   - Open `Arduino_Backend.ino`
   - Find line: `String serverIP = "192.168.1.100";`
   - Replace with your computer's local IP address

2. **Find your IP address**:
   ```powershell
   ipconfig | findstr IPv4
   ```

### 3. Start Backend Server

```bash
# Start the server
npm start

# Or for development with auto-reload
npm run dev
```

Expected output:
```
🚀 ESP32 Security Backend Server started!
📡 HTTP Server: http://localhost:3000
🔌 WebSocket Server: ws://localhost:8080
📱 Telegram Bot Token: 8481907472:AAFfWh8_okjKpVJPmY6yC85P4NSM5LYStOY
💬 Chat ID: 7143533012
⚡ Ready to receive ESP32 data...
```

### 4. Upload Arduino Code

1. **Install required libraries in Arduino IDE**:
   ```
   - WiFi (Built-in)
   - BluetoothSerial (Built-in)
   - HTTPClient (Built-in)
   - ArduinoJson (Library Manager)
   ```

2. **Update WiFi credentials** in `Arduino_Backend.ino`:
   ```cpp
   const char* ssid = "YOUR_WIFI_NAME";
   const char* password = "YOUR_WIFI_PASSWORD";
   ```

3. **Update server IP**:
   ```cpp
   String serverIP = "YOUR_COMPUTER_IP"; // e.g., "192.168.1.100"
   ```

4. **Select ESP32 board** and upload the code

### 5. Open Frontend

1. Open browser and go to: `http://localhost:3000`
2. You should see the security dashboard
3. Check WebSocket connection status

## 📱 Telegram Setup

The system is already configured with a working Telegram bot:
- **Bot Token**: `8481907472:AAFfWh8_okjKpVJPmY6yC85P4NSM5LYStOY`
- **Chat ID**: `7143533012`

To use your own bot:
1. Message [@BotFather](https://t.me/BotFather) on Telegram
2. Create a new bot with `/newbot`
3. Get your bot token
4. Get your chat ID from [@userinfobot](https://t.me/userinfobot)
5. Update both `server.js` and `Arduino_Backend.ino`

## 🔧 Hardware Setup

### Required Components:
- ESP32 Development Board
- Buzzer (Pin 15)
- LED (Pin 2)
- Push Button (Pin 4)
- Breadboard and jumper wires

### Wiring Diagram:
```
ESP32 Pin 15 → Buzzer (+)
ESP32 Pin 2  → LED (+)
ESP32 Pin 4  → Button (Pull-up enabled in code)
ESP32 GND    → Common Ground
ESP32 3.3V   → Power Rails
```

## 🌐 API Endpoints

### Backend Server API:

| Method | Endpoint | Description |
|--------|----------|-------------|
| GET | `/` | Serve frontend dashboard |
| GET | `/api/status` | Get current system state |
| POST | `/api/wifi` | Update WiFi status from ESP32 |
| POST | `/api/bluetooth` | Update Bluetooth status from ESP32 |
| POST | `/api/button` | Emergency button press from ESP32 |
| POST | `/api/clear-alert` | Clear active alerts |
| POST | `/api/heartbeat` | Heartbeat from ESP32 |
| POST | `/api/test-telegram` | Test Telegram connectivity |

### WebSocket Events:

| Event | Description |
|-------|-------------|
| `state_update` | Complete system state |
| `wifi_update` | WiFi status change |
| `bluetooth_connected` | Bluetooth device connected |
| `bluetooth_disconnected` | Bluetooth device disconnected |
| `emergency_button` | Emergency button pressed |
| `alert_cleared` | Alert cleared |
| `activity_log` | New log entry |

## 🔄 System Flow

### Normal Operation:
1. ESP32 connects to WiFi
2. ESP32 sends heartbeat to backend every 30 seconds
3. Backend updates frontend via WebSocket
4. Telegram receives startup notification

### Bluetooth Alert:
1. Bluetooth device disconnects from ESP32
2. ESP32 sends alert to backend `/api/bluetooth`
3. Backend sends Telegram notification
4. Backend broadcasts alert to frontend
5. Frontend shows real-time alert
6. Buzzer and LED activate on ESP32

### Emergency Button:
1. Button pressed on ESP32
2. ESP32 sends emergency to backend `/api/button`
3. Backend sends urgent Telegram message
4. Frontend shows emergency alert
5. Auto-clear after 15 seconds

## 🐛 Troubleshooting

### ESP32 Issues:
- **WiFi connection failed**: Check SSID/password
- **Backend connection failed**: Verify server IP and port
- **Bluetooth not working**: Restart ESP32

### Backend Issues:
- **Port 3000 in use**: Change PORT in server.js
- **WebSocket failed**: Check port 8080 availability
- **Telegram failed**: Verify bot token and chat ID

### Frontend Issues:
- **WebSocket disconnected**: Check backend server status
- **API calls failed**: Verify backend URL

## 📊 Monitoring

### Backend Logs:
```bash
# View real-time logs
npm start

# Logs include:
# - ESP32 connections
# - API requests
# - Telegram messages
# - WebSocket connections
```

### Frontend Dashboard:
- Real-time system status
- Activity logs
- Connection indicators
- Manual controls

## 📱 Telegram Notifications

The system sends notifications for:
- ✅ **System startup**: Server/ESP32 online
- 🌐 **WiFi events**: Connected/disconnected
- 📱 **Bluetooth events**: Device connected/disconnected
- 🆘 **Emergency alerts**: Button pressed
- ✅ **Alert cleared**: Manual or automatic

## 🔒 Security Features

1. **Bluetooth Monitoring**: Detects unauthorized disconnections
2. **Emergency Button**: Immediate alert system
3. **Real-time Notifications**: Instant Telegram alerts
4. **Heartbeat Monitoring**: Detects ESP32 offline status
5. **Activity Logging**: Complete audit trail

## 🏃‍♂️ Quick Test

1. **Start system**: Backend → ESP32 → Frontend
2. **Test Bluetooth**: Connect/disconnect phone to ESP32-Security
3. **Test Emergency**: Press button on ESP32
4. **Test Telegram**: Use "Test Telegram" button on frontend
5. **Check logs**: Monitor activity in frontend dashboard

## 📝 File Structure

```
MMA/
├── package.json          # Node.js dependencies
├── server.js            # Backend server
├── Arduino_Backend.ino  # ESP32 code (updated for backend)
├── Arduino.ino         # ESP32 code (original with direct Telegram)
├── frontend.html       # Updated dashboard
├── frontended.html     # Original dashboard
└── README.md           # This file
```

## 🎯 Success Indicators

When everything works correctly:
- ✅ ESP32 Serial Monitor shows "✅ Backend response: {"success":true...}"
- ✅ Backend console shows "📤 Sending to backend" messages
- ✅ Frontend shows all green status indicators
- ✅ Telegram receives test messages
- ✅ Real-time updates work on frontend

## 🆘 Support

If you encounter issues:
1. Check all IP addresses match
2. Verify WiFi credentials
3. Ensure all ports are free (3000, 8080)
4. Test Telegram bot separately
5. Check browser console for JavaScript errors

---

**🎉 Enjoy your secure ESP32 monitoring system!** 🛡️