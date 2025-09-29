const http = require('http');
const fs = require('fs');
const path = require('path');

const PORT = 8000;

// Simple test data with rotation
let testDataIndex = 0;
const testDataOptions = [
    {
        success: true,
        data: {
            motion: "MOVING",
            wifi: true,
            bluetooth: true,
            emergency: false,
            timestamp: new Date().toISOString()
        }
    },
    {
        success: true,
        data: {
            motion: "STILL",
            wifi: true,
            bluetooth: false,
            emergency: false,
            timestamp: new Date().toISOString()
        }
    },
    {
        success: true,
        data: {
            motion: "NO MOVEMENT",
            wifi: false,
            bluetooth: true,
            emergency: true,
            timestamp: new Date().toISOString()
        }
    }
];

function getTestData() {
    const data = testDataOptions[testDataIndex];
    testDataIndex = (testDataIndex + 1) % testDataOptions.length;
    data.data.timestamp = new Date().toISOString();
    return data;
}

const server = http.createServer((req, res) => {
    console.log(`📡 ${new Date().toLocaleTimeString()} - ${req.method} ${req.url}`);
    
    // CORS headers
    res.setHeader('Access-Control-Allow-Origin', '*');
    res.setHeader('Access-Control-Allow-Methods', 'GET, POST, OPTIONS');
    res.setHeader('Access-Control-Allow-Headers', 'Content-Type');
    
    if (req.method === 'OPTIONS') {
        res.writeHead(200);
        res.end();
        return;
    }
    
    if (req.url === '/api/status') {
        res.setHeader('Content-Type', 'application/json');
        res.writeHead(200);
        const currentData = getTestData();
        res.end(JSON.stringify(currentData));
        return;
    }
    
    if (req.url === '/' || req.url === '/frontend.html') {
        const filePath = path.join(__dirname, 'frontend.html');
        fs.readFile(filePath, (err, content) => {
            if (err) {
                res.writeHead(404);
                res.end('File not found');
                return;
            }
            res.setHeader('Content-Type', 'text/html');
            res.writeHead(200);
            res.end(content);
        });
        return;
    }
    
    res.writeHead(404);
    res.end('Not found');
});

server.listen(PORT, () => {
    console.log(`🚀 Simple Test Server running on http://localhost:${PORT}`);
    console.log(`📡 Test API: http://localhost:${PORT}/api/status`);
    console.log(`🌐 Frontend: http://localhost:${PORT}/frontend.html`);
});

// Handle graceful shutdown
process.on('SIGINT', () => {
    console.log('\n🛑 Shutting down server...');
    server.close(() => {
        console.log('✅ Server closed');
        process.exit(0);
    });
});