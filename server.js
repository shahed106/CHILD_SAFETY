const express = require('express');
const cors = require('cors');
const WebSocket = require('ws');
const axios = require('axios');
const path = require('path');

const app = express();
const PORT = 8000;

// Middleware
app.use(cors({
    origin: ['http://localhost:3000', 'http://127.0.0.1:3000', 'http://localhost:8000', 'http://127.0.0.1:8000'],
    credentials: true
}));
app.use(express.json());
app.use(express.static('.'));  // Serve current directory files

// Request logging middleware
app.use((req, res, next) => {
    console.log(`📥 ${req.method} ${req.url} from ${req.ip}`);
    next();
});

// Telegram Configuration
const TELEGRAM_BOT_TOKEN = '8481907472:AAFfWh8_okjKpVJPmY6yC85P4NSM5LYStOY';
const TELEGRAM_CHAT_ID = '7143533012';

// WebSocket Server for real-time frontend updates
const wss = new WebSocket.Server({ 
    port: 8081, 
    host: '0.0.0.0'  // Listen on all interfaces
});

// WebSocket error handling
wss.on('error', (error) => {
    console.error('❌ WebSocket Server Error:', error);
});

console.log('🔌 WebSocket Server initialized on port 8081');

// System State
let systemState = {
    wifi: {
        connected: false,
        ip: null,
        lastUpdate: null
    },
    bluetooth: {
        connected: false,
        lastUpdate: null
    },
    button: {
        pressed: false,
        lastPress: null
    },
    alert: {
        active: false,
        type: null, // 'bluetooth' or 'button'
        startTime: null
    },
    motion: {
        isMoving: false,
        noMovementAlert: false,
        lastMovement: null,
        lastUpdate: null
    },
    lastHeartbeat: null
};

// Store connected WebSocket clients
let clients = [];

// WebSocket connection handler
wss.on('connection', (ws) => {
    console.log('🔌 Frontend client connected');
    clients.push(ws);
    
    // Send current state to new client
    ws.send(JSON.stringify({
        type: 'state_update',
        data: systemState
    }));
    
    ws.on('close', () => {
        console.log('🔌 Frontend client disconnected');
        clients = clients.filter(client => client !== ws);
    });
});

// Broadcast to all connected clients
function broadcastToClients(data) {
    clients.forEach(client => {
        if (client.readyState === WebSocket.OPEN) {
            client.send(JSON.stringify(data));
        }
    });
}

// Send Telegram Message
async function sendTelegramMessage(message) {
    try {
        const url = `https://api.telegram.org/bot${TELEGRAM_BOT_TOKEN}/sendMessage`;
        const response = await axios.post(url, {
            chat_id: TELEGRAM_CHAT_ID,
            text: message,
            parse_mode: 'HTML'
        });
        
        console.log('✅ Telegram message sent:', message);
        return true;
    } catch (error) {
        console.error('❌ Telegram error:', error.response?.data || error.message);
        return false;
    }
}

// Add activity log
function addActivityLog(message, type = 'info') {
    const timestamp = new Date().toLocaleTimeString();
    const logEntry = {
        timestamp,
        message,
        type // 'info', 'success', 'alert', 'error'
    };
    
    // Broadcast log to frontend
    broadcastToClients({
        type: 'activity_log',
        data: logEntry
    });
    
    console.log(`[${timestamp}] ${message}`);
}

// Routes

// Serve frontend
app.get('/', (req, res) => {
    res.sendFile(path.join(__dirname, 'final-dashboard.html'));
});

// Get current system state
app.get('/api/status', (req, res) => {
    res.json({
        success: true,
        data: systemState,
        timestamp: new Date().toISOString()
    });
});

// WiFi status update from ESP32
app.post('/api/wifi', (req, res) => {
    const { connected, ip } = req.body;
    
    systemState.wifi.connected = connected;
    systemState.wifi.ip = ip;
    systemState.wifi.lastUpdate = new Date().toISOString();
    systemState.lastHeartbeat = new Date().toISOString();
    
    if (connected) {
        addActivityLog(`✅ WiFi connected - IP: ${ip}`, 'success');
        sendTelegramMessage(`👶 <b>Child Safety Monitor</b>\n✅ Network connected\n📍 IP: ${ip}`);
    } else {
        addActivityLog('❌ WiFi disconnected', 'error');
        sendTelegramMessage('👶 <b>Child Safety Monitor</b>\n❌ Network disconnected');
    }
    
    // Broadcast to frontend
    broadcastToClients({
        type: 'wifi_update',
        data: systemState.wifi
    });
    
    res.json({ success: true, message: 'WiFi status updated' });
});

// Bluetooth status update from ESP32
app.post('/api/bluetooth', (req, res) => {
    const { connected } = req.body;
    const wasConnected = systemState.bluetooth.connected;
    
    systemState.bluetooth.connected = connected;
    systemState.bluetooth.lastUpdate = new Date().toISOString();
    systemState.lastHeartbeat = new Date().toISOString();
    
    if (connected && !wasConnected) {
        // Bluetooth connected
        systemState.alert.active = false;
        systemState.alert.type = null;
        
        addActivityLog('📱 Bluetooth device connected', 'success');
        sendTelegramMessage('📱 <b>Child in Range</b>\n✅ Child is within monitoring range');
        
        broadcastToClients({
            type: 'bluetooth_connected',
            data: systemState.bluetooth
        });
        
    } else if (!connected && wasConnected) {
        // Bluetooth disconnected - ALERT!
        systemState.alert.active = true;
        systemState.alert.type = 'bluetooth';
        systemState.alert.startTime = new Date().toISOString();
        
        addActivityLog('🚨 ALERT: Bluetooth disconnected!', 'alert');
        sendTelegramMessage('🚨 <b>CHILD SAFETY ALERT!</b>\n⚠️ Child has gone out of monitoring range\n📍 Please check child location immediately');
        
        broadcastToClients({
            type: 'bluetooth_disconnected',
            data: {
                bluetooth: systemState.bluetooth,
                alert: systemState.alert
            }
        });
    }
    
    res.json({ success: true, message: 'Bluetooth status updated' });
});

// Button press alert from ESP32
app.post('/api/button', (req, res) => {
    const { pressed } = req.body;
    
    if (pressed) {
        systemState.button.pressed = true;
        systemState.button.lastPress = new Date().toISOString();
        systemState.alert.active = true;
        systemState.alert.type = 'button';
        systemState.alert.startTime = new Date().toISOString();
        systemState.lastHeartbeat = new Date().toISOString();
        
        addActivityLog('🆘 EMERGENCY: Button pressed!', 'alert');
        sendTelegramMessage('🆘 <b>CHILD EMERGENCY!</b>\n🔴 Child emergency button pressed\n📍 Immediate assistance required');
        
        broadcastToClients({
            type: 'emergency_button',
            data: {
                button: systemState.button,
                alert: systemState.alert
            }
        });
        
        // Auto-clear button after 15 seconds
        setTimeout(() => {
            if (systemState.alert.type === 'button') {
                systemState.alert.active = false;
                systemState.alert.type = null;
                systemState.button.pressed = false;
                
                addActivityLog('✅ Emergency alert cleared automatically', 'info');
                sendTelegramMessage('✅ <b>Alert Cleared</b>\nEmergency alert cleared after 15 seconds');
                
                broadcastToClients({
                    type: 'alert_cleared',
                    data: systemState
                });
            }
        }, 15000);
    }
    
    res.json({ success: true, message: 'Button status updated' });
});

// Manual alert clear from frontend
app.post('/api/clear-alert', (req, res) => {
    systemState.alert.active = false;
    systemState.alert.type = null;
    systemState.button.pressed = false;
    
    addActivityLog('✅ Alert manually cleared by user', 'info');
    sendTelegramMessage('✅ <b>Alert Cleared</b>\nAlert manually cleared by administrator');
    
    broadcastToClients({
        type: 'alert_cleared',
        data: systemState
    });
    
    res.json({ success: true, message: 'Alert cleared' });
});

// Heartbeat from ESP32
app.post('/api/heartbeat', (req, res) => {
    const { wifi_connected, bluetooth_connected } = req.body;
    
    // Update system state
    systemState.lastHeartbeat = new Date().toISOString();
    
    // If we receive heartbeat, WiFi is definitely connected
    const wasWiFiConnected = systemState.wifi.connected;
    systemState.wifi.connected = true;
    systemState.wifi.lastUpdate = new Date().toISOString();
    
    // Try to get ESP32 IP from request headers
    const clientIP = req.ip || req.connection.remoteAddress || req.socket.remoteAddress;
    if (clientIP && clientIP !== '127.0.0.1' && clientIP !== '::1') {
        systemState.wifi.ip = clientIP.replace('::ffff:', ''); // Remove IPv6 prefix if present
    }
    
    // Update WiFi status if it changed
    if (!wasWiFiConnected) {
        addActivityLog(`📶 WiFi Connection detected via heartbeat - IP: ${systemState.wifi.ip || 'Unknown'}`, 'success');
        
        // Broadcast WiFi connected to frontend
        broadcastToClients({
            type: 'wifi_update',
            data: systemState.wifi
        });
    }
    
    // Update Bluetooth status from heartbeat data
    if (typeof bluetooth_connected !== 'undefined') {
        const wasBtConnected = systemState.bluetooth.connected;
        systemState.bluetooth.connected = bluetooth_connected;
        systemState.bluetooth.lastUpdate = new Date().toISOString();
        
        // Only broadcast if status changed
        if (wasBtConnected !== bluetooth_connected) {
            if (bluetooth_connected) {
                addActivityLog('📱 Bluetooth connected (from heartbeat)', 'success');
                broadcastToClients({
                    type: 'bluetooth_connected',
                    data: systemState.bluetooth
                });
            } else {
                addActivityLog('📱 Bluetooth disconnected (from heartbeat)', 'alert');
                broadcastToClients({
                    type: 'bluetooth_disconnected',
                    data: {
                        bluetooth: systemState.bluetooth,
                        alert: systemState.alert
                    }
                });
            }
        }
    }
    
    // Broadcast heartbeat status to frontend
    broadcastToClients({
        type: 'heartbeat_received',
        data: {
            timestamp: systemState.lastHeartbeat,
            wifi: systemState.wifi,
            bluetooth: systemState.bluetooth
        }
    });
    
    res.json({ success: true, timestamp: systemState.lastHeartbeat });
});

// Motion Detection endpoint
app.post('/api/motion', async (req, res) => {
    try {
        const { moving, noMovementAlert, message } = req.body;
        
        // Update motion state
        systemState.motion = {
            isMoving: moving || false,
            noMovementAlert: noMovementAlert || false,
            lastMovement: moving ? new Date().toISOString() : systemState.motion?.lastMovement,
            lastUpdate: new Date().toISOString()
        };
        
        // Log motion activity
        if (moving) {
            addActivityLog('👶 Child motion detected', 'success');
        } else if (noMovementAlert) {
            addActivityLog('🚨 ALERT: Child has not moved for 30+ seconds!', 'alert');
            
            // Send Telegram notification for no movement alert
            const alertMessage = `🚨 <b>CHILD SAFETY ALERT</b> 🚨\n\n` +
                                `👶 <b>No Movement Detected!</b>\n` +
                                `⏰ Child has not moved for 30+ seconds\n` +
                                `📍 Please check on the child immediately\n\n` +
                                `🕐 Time: ${new Date().toLocaleString()}\n` +
                                `📱 ESP32 Child Monitor`;
            
            await sendTelegramMessage(alertMessage);
        } else {
            addActivityLog('😴 Child movement stopped', 'info');
        }
        
        // Broadcast motion update to frontend
        broadcastToClients({
            type: 'motion_update',
            data: systemState.motion
        });
        
        res.json({ 
            success: true, 
            message: 'Motion status updated',
            motion: systemState.motion
        });
    } catch (error) {
        console.error('❌ Motion endpoint error:', error);
        res.status(500).json({ success: false, error: error.message });
    }
});

// Test Telegram
app.post('/api/test-telegram', async (req, res) => {
    const { message } = req.body;
    const testMessage = message || '🧪 Test message from Child Safety Monitor Backend Server';
    
    const success = await sendTelegramMessage(testMessage);
    
    if (success) {
        addActivityLog('📤 Test Telegram message sent', 'success');
        res.json({ success: true, message: 'Telegram test sent successfully' });
    } else {
        addActivityLog('❌ Telegram test failed', 'error');
        res.json({ success: false, message: 'Telegram test failed' });
    }
});

// Error handling
app.use((err, req, res, next) => {
    console.error('Server error:', err);
    res.status(500).json({ success: false, message: 'Internal server error' });
});

// Start server
app.listen(PORT, '0.0.0.0', () => {
    console.log('🚀 Child Safety Monitor Backend Server started!');
    console.log(`📡 HTTP Server: http://localhost:${PORT}`);
    console.log(`📡 External Access: http://0.0.0.0:${PORT}`);
    console.log(`🔌 WebSocket Server: ws://localhost:8081`);
    console.log(`📱 Telegram Bot Token: ${TELEGRAM_BOT_TOKEN}`);
    console.log(`💬 Chat ID: ${TELEGRAM_CHAT_ID}`);
    console.log('⚡ Ready to receive ESP32 data...');
    
    // Send startup notification
    sendTelegramMessage('🚀 <b>Child Safety Monitor</b>\n✅ Backend server started\n� Ready to monitor child safety');
});

// Graceful shutdown
process.on('SIGINT', () => {
    console.log('\n🛑 Shutting down server...');
    sendTelegramMessage('🛑 <b>Child Safety Monitor</b>\n❌ Backend server shutting down');
    process.exit(0);
});