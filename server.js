require('dotenv').config({ path: './port.env' }); // Read env File To get A Port Numbers
const express = require('express'); // A library that helps you create Web Servers and APIs.
const { DatabaseSync } = require('node:sqlite'); // Sqlite Library
const http = require('http'); // HTTP Library
const { Server } = require("socket.io"); // Server Library - Real Time Running Web

const app = express(); // To Write API
const server = http.createServer(app); // Connect Internet
const io = new Server(server); // This variable acts as a broadcasting station.
//  Whenever there is new data, you use io.emit(...) to push it directly to the web interface.

const PORT = process.env.PORT || 3939; // import PORT

app.use(express.json());
app.use(express.static('public')); // Serving the Web interface

// Database Setup 
const db = new DatabaseSync('./sensor_data.db');
db.exec(`CREATE TABLE IF NOT EXISTS sensor_records (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    soil INTEGER, temp REAL, hum REAL, water INTEGER, 
    timestamp DATETIME DEFAULT CURRENT_TIMESTAMP
)`);

let currentProfile = 1; // 1:LEAFY, 2:ROOT, 3:MUSHROOM, 4:FRUIT
let gardenMode = 1;     // 1: INDOOR (Trong nhà), 2: OUTDOOR (Ngoài trời)

// API FOR WEB UI TO SWITCH TREES AND MODES
app.post('/api/profile', (req, res) => {
    currentProfile = req.body.profile;
    res.status(200).json({ message: "OK", profile: currentProfile });
});

app.post('/api/mode', (req, res) => {
    gardenMode = req.body.mode;
    res.status(200).json({ message: "OK", mode: gardenMode });
});

// API FOR PICO W TO RETRIEVE CURRENT CONFIGURATION
app.get('/api/config', (req, res) => {
    res.status(200).json({ profile: currentProfile, mode: gardenMode });
});

// API to receive data from PICO W
app.post('/api/data', (req, res) => {
    const { soil, temp, hum, water, pump } = req.body;
    const sql = `INSERT INTO sensor_records (soil, temp, hum, water) VALUES (?, ?, ?, ?)`;
    
    try {
        const insert = db.prepare(sql);
        insert.run(soil, temp, hum, water);
        
        const rowData = {
            timestamp: new Date().toISOString(),
            data: { soil, temp, hum, water, pump },
            config: { profile: currentProfile, mode: gardenMode }
        };
        
        // Push data via WebSocket to update numbers on the Web UI instantly
        io.emit('sensor_update', rowData); 
        res.status(200).json({ status: "success" });
    } catch (err) {
        res.status(500).json({ status: "error" });
    }
});

// API History
app.get('/api/history', (req, res) => {
    try {
        const rows = db.prepare(`SELECT * FROM sensor_records ORDER BY id DESC LIMIT 10`).all();
        res.status(200).json({ history: rows });
    } catch (err) {
        res.status(500).json({ error: err.message });
    }
});

server.listen(PORT, '0.0.0.0', () => {
    console.log(`Backend + Socket.IO running at http://localhost:${PORT}`);
});