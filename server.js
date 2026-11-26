//Read .env File
require('dotenv').config({ path: './port.env' }); 

const express = require('express');
const { DatabaseSync } = require('node:sqlite'); // Use a built-in module
const app = express();


const PORT = process.env.PORT;

app.use(express.json());

// DATABASE SETUP USE node:sqlite
const db = new DatabaseSync('./sensor_data.db');
console.log("Connected to SQLite database (built-in).");

// Create table if it doesn't exist
db.exec(`CREATE TABLE IF NOT EXISTS sensor_records (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    soil INTEGER,
    temp REAL,
    hum REAL,
    timestamp DATETIME DEFAULT CURRENT_TIMESTAMP
)`);

// 1. POST ENDPOINT: Receive data from Pico W
app.post('/api/data', (req, res) => {
    console.log("Receiving data from Pico W:", req.body);
    
    const { soil, temp, hum } = req.body;

    try {
        const insert = db.prepare(`INSERT INTO sensor_records (soil, temp, hum) VALUES (?, ?, ?)`);
        insert.run(soil, temp, hum);
        res.status(200).json({ status: "success", message: "Data saved to database" });
    } catch (err) {
        res.status(500).json({ status: "error", message: err.message });
    }
});

// 2. GET endpoint: Retrieve the latest data
app.get('/api/data', (req, res) => {
    try {
        const query = db.prepare(`SELECT * FROM sensor_records ORDER BY id DESC LIMIT 1`);
        const row = query.get();
        
        if (!row) {
            return res.status(200).json({ message: "No data" });
        }
        
        res.status(200).json({
            timestamp: row.timestamp,
            data: { soil: row.soil, temp: row.temp, hum: row.hum }
        });
    } catch (err) {
        res.status(500).json({ error: err.message });
    }
});

// 3. GET ENDPOINT: Retrieve the entire history
app.get('/api/history', (req, res) => {
    try {
        const query = db.prepare(`SELECT * FROM sensor_records ORDER BY id DESC LIMIT 50`);
        const rows = query.all();
        
        res.status(200).json({
            total: rows.length,
            history: rows
        });
    } catch (err) {
        res.status(500).json({ error: err.message });
    }
});

// Start the server
app.listen(PORT, '0.0.0.0', () => {
    console.log(` Backend Server Run Successfully!`);
    console.log(` URL: http://localhost:${PORT}`);
});