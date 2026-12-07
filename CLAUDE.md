# CLAUDE.md

Context for Claude Code. User-facing setup is in `README.md`.

## What this is
Final year project: smart agriculture web app (IoT sensors, geofence, crop disease and yield ML, marketplace, auctions, Sepolia sales). Academic prototype.

## Layout
- `frontend/`: React 18 + Vite + Tailwind, plain JSX. Routes in `src/App.jsx`, screens in `src/pages/`.
- `backend/server.js`: the whole API (ES modules, Express 5) plus the MQTT to WebSocket bridge on `/mqtt`.
- `backend/model/cropDisease/` (FastAPI :8001), `backend/model/cropYield/` (FastAPI :8002).
- `backend/gps/`: Flask service on :8000. Neither the frontend nor `server.js` calls it.
- `backend/schema/`: run `base_schema.sql` then `auction_schema.sql`.
- `frontend/src/blockchain/`: contract address and ABI. Source is `PredictionRecord.sol`.

## Commands
```bash
docker compose up --build                 # whole stack, http://localhost
docker compose up --build backend         # one service
docker compose logs -f backend
cd frontend && npm run dev                # :5173
cd frontend && npm run build
cd backend && node server.js
```
There are no automated tests. `npm run lint` exists in `frontend/` and has not been verified as clean.
To check a change: build, run the stack, exercise the page or route. Mosquitto runs on the host, not in Compose.

```bash
mosquitto_pub -t environment/data -m '{"node_id":"node1","temp":28.5,"hum":70,"soil_pct":45,"soil_raw":2100,"motor":"OFF"}'
mosquitto_pub -t esp32/gps -m '{"lat":11.05,"lng":76.95}'
```

## Things that are easy to get wrong
- **Auth:** the bearer token is the user's UUID (`authMiddleware`). It is not a JWT. `JWT_SECRET` only appears in unused code.
- **Dead code:** `backend/routes/`, `backend/services/auctionWebSocketManager.js`, `backend/supabase.js`, `AUCTION_INTEGRATION.js` and `server.js.bak` are not used by the running server. Edit `server.js`.
- **Database access:** `server.js` uses the anon key; `SensorReadings.jsx` also queries Supabase from the browser.
- **Schema:** `base_schema.sql` was reconstructed from the queries in code. If you add a column in code, add it there.
- **Env:** `VITE_*` values are baked in at build time. In Docker, a local Supabase is `host.docker.internal:54321` for the backend and `localhost:54321` for the browser.
- **API base URL:** the logic is repeated in several pages (some ignore `src/utils/apiConfig.js`). Check each when changing it.
- **District lookup:** the app uses `frontend/src/utils/district_latlong.csv`, not the root copy.
- **Disease image:** the Dockerfile installs CPU-only PyTorch on purpose. Keep it.
- **Static pages:** `WaterLevel.jsx` shows hardcoded values; `WaterControl.jsx` has no route.
- **Large folder:** `data_preprocessing/` holds about 17,000 images. Exclude it from searches.

## Rules
- Never commit `.env` files, keys or certificates. Update `.env.example` when adding a variable.
- Never put a `service_role` or secret Supabase key in the frontend.
- Do not send blockchain transactions without the user asking; reads are fine.
- Keep `README.md` in step with behaviour changes.
