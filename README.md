# IoE Smart Agriculture Platform

A final year project that brings farm monitoring, crop intelligence and crop selling into one web app:

- reads **field sensors** and a **GPS tracker** over MQTT
- detects **crop diseases** from leaf photos and predicts **crop yield** with trained ML models
- lets farmers **sell crops** through a marketplace and auctions
- records sales on the **Ethereum Sepolia** test blockchain

## Contents

1. [Features](#features)
2. [How it works](#how-it-works)
3. [Quick start](#quick-start)
4. [Using the app](#using-the-app)
5. [Test without hardware](#test-without-hardware)
6. [Run without Docker](#run-without-docker)
7. [ESP32 devices](#esp32-devices)
8. [Blockchain](#blockchain)
9. [Reference](#reference)
10. [Troubleshooting](#troubleshooting)
11. [Known limitations](#known-limitations)

## Features

| Feature | What it does | Page |
|---|---|---|
| Sensor readings | Live temperature, humidity, soil moisture and motor state; link devices | `/sensor-readings` |
| Geofence | Draw a farm boundary and see whether the GPS tracker is inside it | `/geofence-map` |
| Disease prediction | Upload a rice, corn or wheat leaf photo to get a diagnosis and treatment | `/crop-disease-prediction` |
| Yield prediction | Estimates tons per hectare from location, season, soil and NASA weather data | `/crop-prediction` |
| Marketplace | Farmers list crops at a fixed price, buyers purchase | `/marketplace` |
| Auctions | Farmers open timed auctions, buyers bid, farmers accept or reject | `/auction-listing`, `/auction-management` |
| Purchases | A buyer's purchase history | `/buyer-dashboard` |
| On-chain sales | Create, bid on and confirm sales through MetaMask | `/blockchain-sales` |
| Water level | Demo screen with fixed sample values | `/water-level` |

There are two account types, **farmer** and **buyer**. Buyers get a shorter menu.

## How it works

```mermaid
flowchart LR
  ESP[ESP32 sensors and GPS] -- MQTT 1883 --> MQ[Mosquitto broker]
  MQ --> API[Express backend :3001]
  UI[React app :80] -- HTTP and WebSocket --> API
  UI -- reads sensor history --> DB[(Supabase PostgreSQL)]
  API --> DB
  API --> DIS[Disease model :8001]
  API --> YLD[Yield model :8002]
  API --> NASA[NASA POWER weather]
  UI -- MetaMask --> ETH[Sepolia smart contract]
```

- **Sensors:** the backend subscribes to MQTT, saves each reading to the `telemetry` table and forwards it to the browser over the `/mqtt` WebSocket.
- **Geofence:** the browser saves the boundary through the backend. The backend checks each GPS message against it and pushes "inside" or "outside" to the browser.
- **Predictions:** the backend forwards requests to two small Python (FastAPI) services.
- **Blockchain:** the browser talks to the contract directly. The backend is not involved.

There is also a Flask geofence service on port 8000. Docker starts it, but the web app does not currently call it.

### Tech stack

| Layer | Technology |
|---|---|
| Frontend | React 18, Vite, Tailwind CSS, Leaflet, Chart.js, ethers v6 |
| Backend | Node.js 20, Express 5, `ws`, `mqtt` |
| Database | Supabase (PostgreSQL) |
| ML | PyTorch + timm (MobileViT-XXS), CatBoost, FastAPI |
| Blockchain | Solidity 0.8.21, Sepolia |
| Deployment | Docker Compose, nginx |

## Quick start

Takes about 15 minutes, mostly waiting for the first build.

### What you need

| Tool | Check it | Get it |
|---|---|---|
| Git | `git --version` | https://git-scm.com |
| Docker Desktop (running) | `docker compose version` | https://docs.docker.com/get-docker/ |
| Mosquitto (MQTT broker) | `mosquitto -h` | `brew install mosquitto` (macOS), `sudo apt install mosquitto mosquitto-clients` (Ubuntu), https://mosquitto.org/download (Windows) |
| A database | | Supabase cloud, or local (needs Node.js 20) |

Ports 80, 1883, 3001, 8000, 8001 and 8002 must be free.

### Step 1: Clone

```bash
git clone https://github.com/MithileshwaranS/IoE-Smart-Agriculture.git
cd IoE-Smart-Agriculture
```

### Step 2: Create the environment files

```bash
cp backend/.env.example backend/.env
cp frontend/.env.example frontend/.env
```

### Step 3: Set up the database

Pick **one** option.

<details open>
<summary><b>Option A: Supabase cloud (simplest)</b></summary>

1. Create a free project at https://supabase.com.
2. Open **SQL Editor** and run `backend/schema/base_schema.sql`, then `backend/schema/auction_schema.sql`. The order matters.
3. From **Project Settings → API**, copy the Project URL and the **anon** key into:

| File | Variables |
|---|---|
| `backend/.env` | `SUPABASE_URL`, `SUPABASE_ANON_KEY` |
| `frontend/.env` | `VITE_SUPABASE_URL`, `VITE_SUPABASE_ANON_KEY` |

</details>

<details>
<summary><b>Option B: Local Supabase in Docker (no account needed)</b></summary>

Run these from the project root:

```bash
mkdir ../local-db && cd ../local-db
npx supabase init
mkdir -p supabase/migrations
cp ../IoE-Smart-Agriculture/backend/schema/base_schema.sql    supabase/migrations/20260101000000_base.sql
cp ../IoE-Smart-Agriculture/backend/schema/auction_schema.sql supabase/migrations/20260101000001_auction.sql
npx supabase start
npx supabase status -o env     # shows ANON_KEY
cd ../IoE-Smart-Agriculture
```

Then set:

| File | URL | Key |
|---|---|---|
| `backend/.env` | `SUPABASE_URL=http://host.docker.internal:54321` | `SUPABASE_ANON_KEY=<ANON_KEY>` |
| `frontend/.env` | `VITE_SUPABASE_URL=http://localhost:54321` | `VITE_SUPABASE_ANON_KEY=<ANON_KEY>` |

If you run the backend without Docker, use `http://localhost:54321` in `backend/.env` too.

</details>

> **Security:** the app uses the anon key and has no Row Level Security policies, so anyone with that key can read and write the tables. Use demo data only. Never put the `service_role` or secret key in `frontend/.env`.

### Step 4: Start the MQTT broker

In a separate terminal, and leave it running:

```bash
printf 'listener 1883\nallow_anonymous true\n' > mosquitto.conf
mosquitto -c mosquitto.conf -v
```

This allows connections without a password, so use it on a trusted network only. If the port is busy, a Mosquitto service may already be running; stop it first.

### Step 5: Build and run

```bash
docker compose up --build
```

The first build is slow because it downloads PyTorch. It is ready when `docker compose ps` shows the services as **healthy**.

### Step 6: Open it

Go to **http://localhost**, choose **farmer** or **buyer**, register, and log in.

To stop: `docker compose down` (add `-v` to also delete uploads and saved data in Docker volumes).

## Using the app

A walkthrough that shows most features. Use a normal window for the farmer and a private window for the buyer.

1. **Farmer:** open **Create Auction** and start an auction.
2. **Buyer:** open **Auction Listing** and place a bid. Refresh to see changes.
3. **Farmer:** accept the bid.
4. **Farmer:** add a crop in **Marketplace**. **Buyer:** buy some, then check **My Purchases**.
5. **Farmer:** open **Disease Prediction**, pick a crop and upload a leaf photo. Sample corn images are in `data_preprocessing/data/`.
6. **Farmer:** open **Crop Yield Prediction**, choose state, district, season and crop, then predict.
7. **Farmer:** open **Sensor Readings** and **Geo Fence**, then send the test messages below.

## Test without hardware

**Sensor reading** (appears on Sensor Readings):

```bash
mosquitto_pub -t environment/data -m '{"node_id":"node1","temp":28.5,"hum":70,"soil_pct":45,"soil_raw":2100,"motor":"OFF"}'
```

**GPS position** (save a boundary on the Geo Fence page first and keep the page open):

```bash
mosquitto_pub -t esp32/gps -m '{"lat":11.05,"lng":76.95}'
```

Change the numbers to a point inside or outside your boundary.

`backend/data/mqtt.py` publishes random rows from a dataset every 10 seconds. Its column names differ from the fields above, so the live pages do not display its values.

## Run without Docker

Useful while editing code. You need Node.js 20 and Python 3.10, plus steps 1 to 4 above. Run each block in its own terminal from the project root.

```bash
# Backend: http://localhost:3001
cd backend && npm install && node server.js
```
```bash
# Frontend with hot reload: http://localhost:5173
cd frontend && npm install && npm run dev
```
```bash
# Disease model: port 8001
cd backend/model/cropDisease && python3 -m venv venv && source venv/bin/activate && pip install -r requirements.txt && python diseasePrediction.py
```
```bash
# Yield model: port 8002
cd backend/model/cropYield && python3 -m venv venv && source venv/bin/activate && pip install -r requirements.txt && python cropYieldService.py
```
```bash
# Optional Flask geofence service: port 8000
cd backend/gps && python3 -m venv venv && source venv/bin/activate && pip install -r requirements.txt && python geofence_server.py
```

On Windows, activate with `venv\Scripts\activate`.

## ESP32 devices

The repository has the **key generation** sketch only. Firmware that reads sensors or GPS and publishes to MQTT is not included.

1. Flash `firmware/esp32_keygen/esp32_keygen.ino` and open the serial monitor at 115200 baud. Note the hardware ID. The sketch creates a P-256 key pair and prints both keys, so remove the private key printing before real use.
2. Allow the device to register by adding a one-time token in Supabase:
   ```sql
   insert into bootstrap_tokens (token, hw_id, device_type, expires_at)
   values ('choose-a-token', 'YOUR_HW_ID', 'sensor', now() + interval '7 days');
   ```
   `device_type` is `sensor` or `gps`.
3. The device calls `POST /api/registerDevice` with `hw_id`, `pubkey`, `ts` (Unix seconds, within 5 minutes), `bootstrap_token` and `signature` (base64 DER ECDSA-SHA256 of `hw_id|pubkey|ts`). The reply has the device ID and the MQTT server, port and topic.
4. On **Sensor Readings**, register the hardware ID to link it to your account.
5. Set `MQTT_HOST` to your computer's LAN IP so devices can reach the broker. With Docker, change it under `environment:` in `docker-compose.yml`.

## Blockchain

1. Install [MetaMask](https://metamask.io) and switch to the **Sepolia** test network.
2. Get free test ETH from a Sepolia faucet to pay gas.
3. Open **On-Chain Sales** and connect your wallet.
4. A farmer creates a sale, a buyer (with a different wallet) bids, and the farmer confirms.

Deployed contract: `0x011c3f24343bC0A65F9064653A906b16D587b22f`

| Function | Does | Rule enforced by the contract |
|---|---|---|
| `createSale(batchId, quantity, basePrice)` | New sale | none |
| `placeBid(saleId, amount)` | Bid | higher than the current bid, sale not confirmed |
| `confirmSale(saleId)` | Close the sale | only the farmer who created it |
| `getSale(saleId)`, `getTotalSales()` | Read | none |

Bids are recorded numbers. **No money or ETH changes hands** apart from gas.

To use your own contract, deploy `PredictionRecord.sol` (for example with [Remix](https://remix.ethereum.org)), then update the address in `frontend/src/blockchain/blockchain.js` and the ABI in `frontend/src/blockchain/PredictionRecord.json`.

## Reference

### Project layout

```
frontend/src/pages/        One file per screen
frontend/src/components/   Shared UI, wallet and sale components
frontend/src/blockchain/   Contract address, ABI, wallet connection
backend/server.js          All API routes and the MQTT-to-WebSocket bridge
backend/schema/            Database SQL
backend/model/             Disease and yield services with trained weights
backend/gps/               Flask geofence service and GPS test scripts
backend/data/              Datasets and a sensor simulator
IotBroker/edge.py          Optional logger: MQTT to CSV and Supabase
firmware/                  ESP32 key generation sketch
data_preprocessing/        Leaf image dataset and balancing script
PredictionRecord.sol       Smart contract
docker-compose.yml         Runs the five services
```

### Environment variables

| Variable | File | Meaning |
|---|---|---|
| `SUPABASE_URL`, `SUPABASE_ANON_KEY` | backend | Database (required) |
| `PORT` | backend | API port, default 3001 |
| `MQTT_BROKER_URL` | backend | Broker the backend connects to |
| `MQTT_HOST`, `MQTT_PORT` | backend | Broker address given to devices |
| `ML_SERVER_URL`, `YIELD_SERVER_URL` | backend | Full URL ending in `/predict` |
| `VITE_SUPABASE_URL`, `VITE_SUPABASE_ANON_KEY` | frontend | Database (required) |
| `VITE_API_BASE_URL`, `VITE_WS_BASE_URL` | frontend | Optional backend address override |

Docker Compose overrides the MQTT and model URLs. Frontend variables are fixed at build time, so rebuild after changing them.

### Ports

| Service (Compose name) | Port |
|---|---|
| `frontend` (dev server: 5173) | 80 |
| `backend` | 3001 |
| `geofence` | 8000 |
| `mlserver` | 8001 |
| `cropprediction` | 8002 |
| Mosquitto (runs on the host) | 1883 |

### Main API routes

All on port 3001. "Auth" means the header `Authorization: Bearer <user id>`.

| Route | Auth |
|---|---|
| `POST /api/register`, `POST /api/login` | no |
| `GET /api/profile` | yes |
| `POST /api/predict` (form fields `image`, `cropType`) | no |
| `POST /api/crop-yield/predict` | no |
| `GET /api/nasa-power/monthly-point` | no |
| `GET /api/marketplace/listings` | no |
| `POST/PUT/DELETE /api/marketplace/listings`, `POST /api/marketplace/purchase` | yes |
| `GET /api/auctions`, `GET /api/auctions/:id` | no |
| `POST /api/auctions`, `POST /api/bids` | yes |
| `POST /api/auctions/:auctionId/accept-bid` or `reject-bid` | yes |
| `POST /api/geofence/save`, `GET /api/geofence/latest` | no |
| `POST /api/devices/add`, `GET /api/devices/my`, `DELETE /api/devices/disconnect` | no |
| `GET /health` | no |

### ML models

| File | Used for | Output |
|---|---|---|
| `mobilevit_rice2.pth` | Rice | Bacterial leaf blight, brown spot, leaf blast, leaf scald, healthy, unclassified |
| `mobilevit_corn1.pth` | Corn | Blight, common rust, gray leaf spot, healthy, unclassified |
| `mobilevit_wheat.pth` | Wheat | Brown rust, loose smut, septoria, yellow rust, healthy, unknown |
| `crop_yield_catboost.cbm` | Yield | Tons per hectare |
| `mobilevit_rice3.pth`, `catboost_yield_model_v2.cbm` | Not loaded | Spare versions |

Low-confidence images are reported as unclassified. Only corn images are included in the repository.

## Troubleshooting

| Problem | Fix |
|---|---|
| `port is already allocated` | Find it with `lsof -i :80` (use the port in the error) and stop that process |
| Backend exits: "Missing required environment variables" | Fill in `backend/.env` |
| Blank page | Fill in `frontend/.env`, then `docker compose up --build frontend` |
| Register or login fails | Check both SQL files ran; see `docker compose logs backend` |
| `permission denied` or "row-level security" errors | In Supabase, turn RLS off for the project tables, and run `grant all on all tables in schema public to anon;` |
| Cloud project address stops resolving | Free Supabase projects pause when idle; restore it in the dashboard |
| No live sensor data | Mosquitto must run with `listener 1883`; backend logs should say "Connected to MQTT broker" |
| Disease prediction fails right after start | Wait for `mlserver` to be healthy |
| Wallet shows no sales | Switch MetaMask to Sepolia |

Logs: `docker compose logs -f <service>`.

## Known limitations

This is an academic prototype. **Do not expose it to the internet.**

- The user's ID is the access token. There are no signed sessions or expiry.
- Prediction, geofence and device routes need no authentication.
- Auction pages have no live push updates; `backend/services/auctionWebSocketManager.js` is not connected.
- `backend/routes/` is not used; all routes are in `server.js`.
- Water level values are fixed samples, and the water control page is not linked.
- There are no automated tests.
