const express = require('express');
const http = require('http');
const WebSocket = require('ws');
const cors = require('cors');
const bodyParser = require('body-parser');
const path = require('path');
require('dotenv').config();

const app = express();
const server = http.createServer(app);
const wss = new WebSocket.Server({ server });

// Middleware
app.use(cors());
app.use(bodyParser.json());

// Serve static files
app.use(express.static(path.join(__dirname, '..')));

// WebSocket connection handling
wss.on('connection', ws => {
    console.log('Client connected via WebSocket');
    
    ws.on('message', message => {
        console.log(`Received: ${message}`);
        // Echo back the message
        ws.send(`Echo: ${message}`);
    });
    
    ws.on('close', () => {
        console.log('Client disconnected');
    });
    
    // Send welcome message
    ws.send('Welcome to Amazon Q IDE!');
});

// Basic API routes
app.get('/', (req, res) => {
    res.sendFile(path.join(__dirname, '..', 'index.html'));
});

app.get('/api/health', (req, res) => {
    res.json({ 
        status: 'healthy', 
        timestamp: new Date().toISOString(),
        service: 'Amazon Q IDE Server'
    });
});

app.get('/api/status', (req, res) => {
    res.json({
        server: 'Amazon Q IDE',
        version: '1.0.0',
        status: 'running',
        features: [
            'Amazon Q Integration',
            'Real-time Chat',
            'Code Completion',
            'File Management',
            'WebSocket Support'
        ]
    });
});

// Error handling
app.use((err, req, res, next) => {
    console.error('Server error:', err);
    res.status(500).json({ error: 'Internal server error' });
});

const PORT = process.env.PORT || 3000;
const HOST = process.env.HOST || 'localhost';

server.listen(PORT, HOST, () => {
    console.log('Amazon Q IDE Server Started');
    console.log(`Server running at http://${HOST}:${PORT}`);
    console.log(`WebSocket available at ws://${HOST}:${PORT}`);
    console.log('Open your browser and navigate to the URL above');
});

// Graceful shutdown
process.on('SIGTERM', () => {
    console.log('Received SIGTERM, shutting down gracefully...');
    server.close(() => {
        console.log('Server shutdown complete');
        process.exit(0);
    });
});

process.on('SIGINT', () => {
    console.log('Received SIGINT, shutting down gracefully...');
    server.close(() => {
        console.log('Server shutdown complete');
        process.exit(0);
    });
});
