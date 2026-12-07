# IoE Smart Agriculture Platform

Final year project: IoT sensor monitoring, ML crop disease and yield prediction, GPS geofencing, a crop marketplace with auctions, and sales records on the Ethereum Sepolia testnet.

## Features

| Feature | What it does | Route |
|---|---|---|
| Sensor readings | Temperature, humidity, soil moisture and motor state over MQTT; link devices | `/sensor-readings` |
| Water level | Water level view | `/water-level` |
| Crop disease prediction | Rice, corn and wheat leaf images (MobileViT, PyTorch) | `/crop-disease-prediction` |
| Crop yield prediction | CatBoost model with NASA POWER weather data | `/crop-prediction` |
| Geofencing | Draw a boundary and see whether a GPS tracker is inside it | `/geofence-map` |
| Marketplace | Farmers list crops, buyers purchase | `/marketplace`, `/buyer-dashboard` |
| Auctions | Create auctions and bid | `/auction-listing`, `/auction-management` |
| Blockchain sales | On-chain sale records via MetaMask | `/blockchain-sales` |

## Architecture

```
ESP32 sensors / GPS --MQTT--> Mosquitto (1883)
                                  |
Browser (React, :80) <--HTTP/WS--> Express backend (:3001) <--> Supabase (PostgreSQL)
        |                           |-- Disease model, FastAPI (:8001)
        |-- MetaMask --> Sepolia    |-- Yield model, FastAPI   (:8002)
                                    '-- Geofence, Flask        (:8000)
```

## Project layout

```
frontend/             React 18 + Vite + Tailwind (served by nginx in Docker)
backend/server.js     Express API and MQTT-to-WebSocket bridge
backend/schema/       SQL for Supabase
backend/model/        cropDisease and cropYield services with trained weights
backend/gps/          Geofence server and GPS test scripts
backend/data/         Sample sensor data and mqtt.py (sensor simulator)
IotBroker/edge.py     Optional edge logger: MQTT -> CSV and Supabase
firmware/             ESP32 sketch that generates the device key pair
data_preprocessing/   Image dataset and augmentation script
PredictionRecord.sol  Smart contract
docker-compose.yml    Runs the five application services
```

## Setup with Docker (recommended)

You need: Git, Docker Desktop, a free [Supabase](https://supabase.com) project, and a Mosquitto MQTT broker for live sensor data.

### 1. Clone

```bash
git clone https://github.com/MithileshwaranS/IoE-Smart-Agriculture.git
cd IoE-Smart-Agriculture
```

### 2. Create the database

In Supabase, open **SQL Editor** and run these two files in order:

1. `backend/schema/base_schema.sql`
2. `backend/schema/auction_schema.sql`

The app talks to Supabase with the anon key and has no Row Level Security policies, so RLS must be **off** for these tables. That means anyone with your anon key can read and write them. Use a throwaway project with demo data only.

### 3. Add environment files

```bash
cp backend/.env.example backend/.env
cp frontend/.env.example frontend/.env
```

Put your Supabase **Project URL** and **anon key** in both files. Never put the `service_role` or secret key in the frontend file.

### 4. Start the MQTT broker (on the host machine)

```bash
# macOS: brew install mosquitto     Ubuntu: sudo apt install mosquitto
printf 'listener 1883\nallow_anonymous true\n' > mosquitto.conf
mosquitto -c mosquitto.conf -v
```

This accepts unauthenticated connections, so run it only on a trusted network.

### 5. Build and run

```bash
docker compose up --build
```

The first build downloads PyTorch and takes a while. Then open **http://localhost** and register a farmer or buyer account.

Stop with `docker compose down`.

### 6. Send test sensor data (no hardware needed)

From the project root, in a new terminal:

```bash
python3 -m venv venv && source venv/bin/activate
pip install pandas paho-mqtt
python backend/data/mqtt.py
```

The simulator publishes dataset columns to `environment/data`, whose names differ from the live sensor fields. To fill the Sensor Readings page, publish a message in the backend's format:

```bash
mosquitto_pub -t environment/data -m '{"node_id":"node1","temp":28.5,"hum":70,"soil_pct":45,"soil_raw":2100,"motor":"OFF"}'
```

## Setup without Docker

Do steps 1 to 4 above. You need Node.js 20 and Python 3.10. Run each block in its own terminal, starting from the project root.

```bash
# Backend
cd backend && npm install && node server.js

# Frontend -> http://localhost:5173
cd frontend && npm install && npm run dev

# Disease model (:8001)
cd backend/model/cropDisease && python3 -m venv venv && source venv/bin/activate && pip install -r requirements.txt && python diseasePrediction.py

# Yield model (:8002)
cd backend/model/cropYield && python3 -m venv venv && source venv/bin/activate && pip install -r requirements.txt && python cropYieldService.py

# Geofence server (:8000)
cd backend/gps && python3 -m venv venv && source venv/bin/activate && pip install -r requirements.txt && python geofence_server.py
```

On Windows, activate with `venv\Scripts\activate`.

## ESP32 devices (optional)

1. Flash `firmware/esp32_keygen/esp32_keygen.ino` and open the serial monitor at 115200 baud. It prints the hardware ID and generates a P-256 key pair. It also prints the private key, so remove that before real use.
2. Add a bootstrap token for the device in Supabase:
   ```sql
   insert into bootstrap_tokens (token, hw_id, device_type, expires_at)
   values ('choose-a-token', 'YOUR_HW_ID', 'sensor', now() + interval '7 days');
   ```
3. The device registers with `POST /api/registerDevice` (`hw_id`, `pubkey`, `ts`, `signature`, `bootstrap_token`). The sensor and GPS publishing firmware is not included in this repository.
4. Set `MQTT_HOST` to your computer's LAN IP, so devices can reach the broker. With Docker, change it under `environment:` in `docker-compose.yml`.

MQTT topics: `environment/data` (sensors) and `esp32/gps` (tracker).

## Blockchain

Install MetaMask, switch to **Sepolia**, and get test ETH from a faucet. The contract address is set in `frontend/src/blockchain/blockchain.js` (`0x011c3f24343bC0A65F9064653A906b16D587b22f`). To use your own, deploy `PredictionRecord.sol` (for example with Remix), then update that address and `frontend/src/blockchain/PredictionRecord.json`.

## Ports

| Service | Port |
|---|---|
| Frontend (Docker / dev) | 80 / 5173 |
| Backend | 3001 |
| Geofence | 8000 |
| Disease model | 8001 |
| Yield model | 8002 |
| MQTT | 1883 |

## Troubleshooting

| Problem | Fix |
|---|---|
| Backend exits with "Missing required environment variables" | Fill in `backend/.env` |
| Blank frontend page | Fill in `frontend/.env`, then rebuild: `docker compose up --build frontend` |
| Register or login fails | Run `base_schema.sql` and check that RLS is off |
| No live sensor data | Check Mosquitto is running with `listener 1883` |
| Port already in use | `lsof -i :80` (or the port), then stop that process |

## Known limitations

This is an academic prototype. Do not expose it to the internet.

- After login, the user's ID is used as the access token. There are no signed sessions.
- Some device and geofence endpoints require no authentication.
- Auction pages do not receive live push updates: `backend/services/auctionWebSocketManager.js` is not connected to `server.js`.
