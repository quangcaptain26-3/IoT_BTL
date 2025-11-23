import express from 'express';
import { WebSocketServer } from 'ws';
import Database from 'better-sqlite3';
import { fileURLToPath } from 'url';
import { dirname, join } from 'path';
import fetch from 'node-fetch';

const __filename = fileURLToPath(import.meta.url);
const __dirname = dirname(__filename);

const app = express();
const PORT = 4242;

// API Keys và URLs
const EXCHANGE_API_KEY = '2cfe3612dbb2777408b8ffe1';
const EXCHANGE_API_URL = `https://v6.exchangerate-api.com/v6/${EXCHANGE_API_KEY}/latest/USD`;
const TIME_API_URL = 'http://api.open-meteo.com/v1/forecast?latitude=21.0285&longitude=105.8542&current_weather=true&timezone=Asia/Bangkok&forecast_days=1';
const WEATHER_API_URL = 'http://api.open-meteo.com/v1/forecast?latitude=21.0285&longitude=105.8542&current_weather=true&timezone=Asia/Bangkok';

// SQLite setup
const db = new Database('iot.db');
db.exec(`
  CREATE TABLE IF NOT EXISTS display_logs (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    content TEXT,
    mode TEXT,
    timestamp INTEGER
  )
`);

const insertLog = db.prepare(`
  INSERT INTO display_logs (content, mode, timestamp)
  VALUES (?, ?, ?)
`);

// Express middleware
app.use(express.static(join(__dirname, 'public')));
app.use(express.json());

const server = app.listen(PORT, () => {
  console.log(`🚀 Server running on http://localhost:${PORT}`);
});

// WebSocket server
const wss = new WebSocketServer({ server });

const clients = new Set();
let espClient = null;

wss.on('connection', (ws, req) => {
  console.log('✅ New client connected');
  clients.add(ws);
  
  ws.on('message', async (data) => {
    try {
      const msg = JSON.parse(data.toString());
      
      if (msg.type === 'esp_hello') {
        espClient = ws;
        console.log('📡 ESP8266 connected!');
        
        ws.send(JSON.stringify({
          type: 'server_hello',
          message: 'Connected to server'
        }));
        
      } else if (msg.type === 'web_command') {
        console.log('📨 Command from web:', msg.mode);
        
        if (espClient && espClient.readyState === 1) {
          let displayData = null;
          
          // Gọi API tương ứng với mode
          switch(msg.mode) {
            case 'time':
              displayData = await getTimeData();
              break;
            case 'date':
              displayData = await getDateData();
              break;
            case 'weather':
              displayData = await getWeatherData();
              break;
            case 'vnd':
              displayData = await getExchangeData('VND');
              break;
            case 'eur':
              displayData = await getExchangeData('EUR');
              break;
            case 'gbp':
              displayData = await getExchangeData('GBP');
              break;
            case 'jpy':
              displayData = await getExchangeData('JPY');
              break;
            case 'cny':
              displayData = await getExchangeData('CNY');
              break;
            case 'aud':
              displayData = await getExchangeData('AUD');
              break;
            case 'all':
              displayData = { mode: 'all', content: 'AUTO' };
              break;
            case 'custom':
              displayData = { mode: 'custom', content: msg.content };
              break;
            default:
              displayData = { mode: 'error', content: 'Unknown mode' };
          }
          
          if (displayData) {
            const command = {
              type: 'display',
              mode: displayData.mode,
              content: displayData.content,
              timestamp: Date.now()
            };
            
            espClient.send(JSON.stringify(command));
            
            // Lưu log
            insertLog.run(displayData.content, displayData.mode, Date.now());
            
            // Phản hồi lại web
            ws.send(JSON.stringify({
              type: 'command_sent',
              success: true,
              data: displayData
            }));
            
            console.log('✅ Sent to ESP8266:', displayData.content);
          }
        } else {
          ws.send(JSON.stringify({
            type: 'error',
            message: 'ESP8266 not connected'
          }));
        }
      }
      
    } catch (err) {
      console.error('❌ Error:', err.message);
    }
  });
  
  ws.on('close', () => {
    clients.delete(ws);
    if (ws === espClient) {
      espClient = null;
      console.log('📡 ESP8266 disconnected');
    }
  });
});

// ============================================
// API FUNCTIONS - Lấy dữ liệu thực từ API
// ============================================

async function getTimeData() {
  try {
    const response = await fetch(TIME_API_URL);
    const data = await response.json();
    
    if (data.current_weather && data.current_weather.time) {
      const timeStr = data.current_weather.time; // "2025-11-23T16:30"
      const time = timeStr.substring(11, 16); // "16:30"
      
      console.log('⏰ Time:', time);
      return {
        mode: 'time',
        content: time
      };
    }
  } catch (err) {
    console.error('❌ Time API error:', err.message);
  }
  
  // Fallback
  const now = new Date();
  const time = `${String(now.getHours()).padStart(2, '0')}:${String(now.getMinutes()).padStart(2, '0')}`;
  return { mode: 'time', content: time };
}

async function getDateData() {
  try {
    const response = await fetch(TIME_API_URL);
    const data = await response.json();
    
    if (data.current_weather && data.current_weather.time) {
      const timeStr = data.current_weather.time; // "2025-11-23T16:30"
      const date = timeStr.substring(0, 10); // "2025-11-23"
      
      // Chuyển sang định dạng DD/MM/YYYY
      const [year, month, day] = date.split('-');
      const dateVN = `${day}/${month}/${year}`;
      
      console.log('📅 Date:', dateVN);
      return {
        mode: 'date',
        content: dateVN
      };
    }
  } catch (err) {
    console.error('❌ Date API error:', err.message);
  }
  
  // Fallback
  const now = new Date();
  const dateVN = `${String(now.getDate()).padStart(2, '0')}/${String(now.getMonth() + 1).padStart(2, '0')}/${now.getFullYear()}`;
  return { mode: 'date', content: dateVN };
}

async function getWeatherData() {
  try {
    const response = await fetch(WEATHER_API_URL);
    const data = await response.json();
    
    if (data.current_weather) {
      const temp = Math.round(data.current_weather.temperature);
      const weatherCode = data.current_weather.weathercode;
      const windSpeed = Math.round(data.current_weather.windspeed);
      
      // Chuyển weather code sang mô tả
      let desc = 'Troi quang';
      if (weatherCode <= 3) desc = 'Co may';
      else if (weatherCode <= 48) desc = 'Co suong mu';
      else if (weatherCode <= 67) desc = 'Co mua';
      else if (weatherCode <= 82) desc = 'Mua to';
      
      const content = `Ha Noi: ${temp}C, ${desc}, Gio: ${windSpeed}km/h`;
      
      console.log('🌤️ Weather:', content);
      return {
        mode: 'weather',
        content: content
      };
    }
  } catch (err) {
    console.error('❌ Weather API error:', err.message);
  }
  
  return { mode: 'weather', content: 'Ha Noi: 25C, Troi quang' };
}

async function getExchangeData(currency) {
  try {
    const response = await fetch(EXCHANGE_API_URL);
    const data = await response.json();
    
    if (data.conversion_rates && data.conversion_rates[currency]) {
      const rate = data.conversion_rates[currency];
      
      let content;
      if (currency === 'VND' || currency === 'JPY') {
        content = `1 USD = ${Math.round(rate)} ${currency}`;
      } else {
        content = `1 USD = ${rate.toFixed(4)} ${currency}`;
      }
      
      console.log(`💱 Exchange ${currency}:`, content);
      return {
        mode: currency.toLowerCase(),
        content: content
      };
    }
  } catch (err) {
    console.error(`❌ Exchange API error (${currency}):`, err.message);
  }
  
  // Fallback
  const fallbackRates = {
    'VND': 25350,
    'EUR': 0.9234,
    'GBP': 0.7891,
    'JPY': 150,
    'CNY': 7.2456,
    'AUD': 1.5497
  };
  
  const rate = fallbackRates[currency] || 1;
  const content = currency === 'VND' || currency === 'JPY' 
    ? `1 USD = ${Math.round(rate)} ${currency}`
    : `1 USD = ${rate.toFixed(4)} ${currency}`;
    
  return { mode: currency.toLowerCase(), content: content };
}

// REST API endpoints
app.get('/api/status', (req, res) => {
  res.json({
    esp_connected: espClient !== null && espClient.readyState === 1,
    clients_count: clients.size,
    uptime: process.uptime()
  });
});

app.get('/api/logs', (req, res) => {
  const logs = db.prepare('SELECT * FROM display_logs ORDER BY timestamp DESC LIMIT 50').all();
  res.json(logs);
});

// Test API endpoint
app.get('/api/test/:mode', async (req, res) => {
  const mode = req.params.mode;
  let data;
  
  switch(mode) {
    case 'time': data = await getTimeData(); break;
    case 'date': data = await getDateData(); break;
    case 'weather': data = await getWeatherData(); break;
    case 'vnd': data = await getExchangeData('VND'); break;
    case 'eur': data = await getExchangeData('EUR'); break;
    default: data = { error: 'Unknown mode' };
  }
  
  res.json(data);
});

console.log(`📡 WebSocket server running on ws://localhost:${PORT}`);
console.log(`🌐 Open http://localhost:4242 in your browser`);
console.log(`🔑 Using ExchangeRate API key: ${EXCHANGE_API_KEY}`);