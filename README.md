# low-latency-orderbook-platform

Production-style, interview-ready low-latency-inspired full-stack market data simulator with a C++20 matching engine, Boost.Beast gateway, WebSocket fan-out, React dashboard, event replay, Docker support, tests, and a benchmark driver.

## Overview

This project simulates a simplified exchange-style market data platform:

- The frontend submits buy and sell limit orders.
- A dedicated backend engine thread validates and matches orders using price-time priority.
- The order book, trades, and latency metrics are broadcast to connected WebSocket clients.
- Recent events are persisted in an in-memory ring buffer for replay and debugging.

This is intentionally not a CRUD app. The codebase is organized around hot-path explainability, low-latency-oriented design choices, and system behavior you can discuss in interviews.

## Architecture

```mermaid
flowchart LR
    UI["React + TypeScript Dashboard"] -->|POST /api/orders| GW["HTTP Gateway (Boost.Beast)"]
    UI -->|GET /api/*| GW
    UI -->|WebSocket /ws| WS["WebSocket Hub"]
    GW -->|enqueue request + wait on promise| ES["EngineService"]
    ES -->|single writer loop| ME["MatchingEngine"]
    ME -->|snapshot + trades| ES
    ES -->|persist recent events| RB["Ring Buffer Event Store"]
    ES -->|optional hook| REDIS["Redis Streams Adapter (optional placeholder)"]
    ES -->|publish events| WS
    ES -->|metrics snapshot| MET["Latency Recorder + Throughput Counters"]
```

## Request Flow

1. The React dashboard sends `POST /api/orders`.
2. The HTTP layer converts JSON into an `OrderRequest`.
3. `EngineService` pushes the request into an internal queue.
4. A dedicated engine worker thread processes requests sequentially.
5. `MatchingEngine` performs price-time priority matching and updates book state.
6. The backend emits:
   - `order_accepted` or `order_rejected`
   - `order_cancelled`
   - `trade_executed`
   - `order_book_updated`
   - `metrics_updated`
7. Events are appended to an in-memory ring buffer and broadcast over WebSocket.
8. Clients update the UI in real time and can replay recent events visually.

## Why This Is Low-Latency-Oriented

- The matching path is single-writer. Order book mutation happens on one dedicated thread, which removes lock contention from the core matching logic.
- Prices are stored internally as integer ticks rather than floating-point values.
- The hot path keeps data structures simple and interview-friendly: ordered price maps with FIFO queues at each level.
- Event replay uses a fixed-size in-memory ring buffer instead of a database query path.
- WebSocket fan-out is separated from matching logic via an engine callback boundary.
- Metrics use rolling counters and a bounded latency sample buffer rather than unbounded storage.
- Resting-order cancellation uses an order-id index that points to stable list iterators, so removing one order does not reshuffle the remaining FIFO order at that price level.

## How It Differs From A Normal CRUD Backend

- There is no ORM or database-centered request path in the core order-processing loop.
- The central problem is deterministic event sequencing and state mutation, not row lifecycle management.
- REST is the control plane; WebSocket is the state distribution plane.
- The benchmark executable exercises the engine directly without HTTP overhead.

## What It Would Take To Push Toward HFT-Grade Systems

- Lock-free or wait-free queues between ingress and engine workers
- Custom allocators and object pools to reduce allocator jitter
- Binary wire protocol instead of JSON
- Snapshot plus incremental depth feed with sequence gap recovery
- CPU pinning, NUMA-aware layout, and cache-line tuning
- Kernel bypass and user-space networking such as DPDK
- Persistent event log optimized for replay and recovery

## Repository Layout

```text
low-latency-orderbook-platform/
  README.md
  docker-compose.yml
  Makefile
  backend/
    CMakeLists.txt
    Dockerfile
    include/
    src/
    tests/
    benchmark/
  frontend/
    package.json
    vite.config.ts
    Dockerfile
    nginx.conf
    src/
```

## Backend Modules

- `engine/`
  - `MatchingEngine`: price-time priority order matching
  - `EngineService`: single-writer queue, event publishing, state snapshots
- `gateway/`
  - Beast HTTP listener and sessions
  - WebSocket session registry and broadcast hub
- `metrics/`
  - bounded latency recorder
  - rolling throughput counters
- `persistence/`
  - recent event ring buffer
  - optional Redis adapter placeholder
- `transport/`
  - JSON serialization and request parsing

## Order Matching Rules

- Limit orders only
- Buy orders cross the best ask when `buy_price >= best_ask`
- Sell orders cross the best bid when `sell_price <= best_bid`
- Trades execute at the resting order price
- FIFO priority is preserved within each price level
- Partial fills leave the residual quantity resting in the book if unmatched
- Cancels remove only the targeted resting order and preserve the relative order of the other orders at that level

## Order ID Lookup

- Each accepted order already receives a unique `order_id` such as `O-42`.
- Inside each symbol book, price levels use FIFO linked lists rather than deques.
- The engine stores `order_id -> { side, price_ticks, list iterator }` in an unordered map.
- On cancel, the engine finds the order in O(1)-style lookup time, erases that specific list node, and leaves the rest of the queue untouched.
- This keeps the design interview-friendly: ordered maps for price discovery, FIFO lists for time priority, and a small index for targeted removal.

## HTTP API

### Health

`GET /health`

Example:

```bash
curl http://localhost:8080/health
```

### Get Order Book

`GET /api/orderbook?symbol=DEMO`

```bash
curl http://localhost:8080/api/orderbook?symbol=DEMO
```

### Get Recent Trades

`GET /api/trades?symbol=DEMO&limit=25`

```bash
curl http://localhost:8080/api/trades?symbol=DEMO&limit=25
```

### Get Metrics

`GET /api/metrics`

```bash
curl http://localhost:8080/api/metrics
```

### Submit Order

`POST /api/orders`

```bash
curl -X POST http://localhost:8080/api/orders \
  -H "Content-Type: application/json" \
  -d '{
    "symbol": "DEMO",
    "side": "buy",
    "price": 30001.50,
    "quantity": 4
  }'
```

The response includes the accepted `order_id`, which can be used later for cancellation.

### Cancel Order

`POST /api/orders/cancel`

```bash
curl -X POST http://localhost:8080/api/orders/cancel \
  -H "Content-Type: application/json" \
  -d '{
    "symbol": "DEMO",
    "orderId": "O-1"
  }'
```

### Recent Events

`GET /api/events/recent?limit=100`

### Replay Events

`GET /api/events/replay?limit=100`

## WebSocket Messages

Connect to:

```text
ws://localhost:8080/ws
```

Message envelope:

```json
{
  "sequence": 17,
  "type": "trade_executed",
  "symbol": "DEMO",
  "timestamp_ms": 1740000000000,
  "payload": {}
}
```

Event types:

- `order_accepted`
- `order_rejected`
- `order_cancelled`
- `order_book_updated`
- `trade_executed`
- `metrics_updated`

## Frontend Dashboard

The dashboard includes:

- System health and connection status
- Latency/throughput stat cards
- Live order entry panel
- Real-time bids and asks with flashing updates
- Recent trades panel
- Rolling Recharts panels for p95 latency, order throughput, and event rate
- Event replay controls with play/pause/reset

## Expected UI States

- Idle startup: health card shows live service, order book is empty, charts are flat
- First resting order: one side of the book lights up and spread remains unavailable until both sides exist
- Trade execution: recent trades panel populates and the replay timeline begins to fill
- WebSocket disconnect: connection badge turns red and auto-reconnect backoff begins

## Local Setup

### Prerequisites

- C++20 compiler
- CMake 3.24+
- Boost.System
- Node.js 22+
- npm 11+

On macOS with Homebrew:

```bash
brew install cmake boost ninja
```

## Run Locally

### Backend

```bash
cd backend
cmake -S . -B build
cmake --build build --target orderbook_server
./build/orderbook_server
```

The backend listens on `http://localhost:8080`.

### Frontend

```bash
cd frontend
npm install
npm run dev
```

The frontend runs at `http://localhost:5173` and proxies API/WebSocket traffic to the backend.

## Run With Docker

From the repository root:

```bash
docker compose up --build
```

Services:

- Frontend: `http://localhost:4173`
- Backend: `http://localhost:8080`
- Redis: `localhost:6379`

## Tests

### Backend Tests

```bash
make backend-test
```

Covers:

- partial fills
- price-time priority
- order book aggregation
- cancel existing order
- cancel nonexistent order
- cancel partially filled remaining order
- order book re-aggregation after cancel
- metrics collector basic correctness

### Frontend Tests

```bash
cd frontend
npm install
npm run test
```

Includes a component test around order-entry validation and submission feedback.

## Benchmark

```bash
cd backend
cmake -S . -B build
cmake --build build --target orderbook_benchmark
./build/orderbook_benchmark 200000
```

Example output shape:

```text
low-latency-orderbook benchmark
orders_processed=200000
elapsed_seconds=0.8421
throughput_orders_per_sec=237500.00
latency_p50_us=1
latency_p95_us=3
latency_p99_us=7
```

Your exact numbers will vary by machine.

## Interview Talking Points

### 30-Second Summary

"I built a low-latency-inspired market data simulator with a C++20 matching engine on a dedicated single-writer thread, a Beast HTTP/WebSocket gateway, bounded in-memory event replay, and a React dashboard for live order book visualization and latency metrics."

### 2-Minute Deep Dive

"The key design choice is separating the control plane from the hot path. HTTP requests enqueue orders, but the matching engine itself runs on a single thread so the order book can mutate without coarse-grained locks. Internally I store prices as integer ticks and preserve price-time priority using ordered price maps and FIFO queues. Once an order is processed, the service emits trade, book, and metrics events into an in-memory ring buffer and broadcasts them over WebSocket. That made it straightforward to build a replay panel and to discuss how I would evolve the design toward higher-throughput systems with lock-free queues, binary protocols, and better memory management."

### Common Follow-Up Questions And Answers

Q: Why not process the order directly in the HTTP handler?  
A: I wanted deterministic sequencing and a clear single-writer boundary so the core matching path stays lock-light and easy to reason about.

Q: Why use integer price ticks?  
A: It avoids floating-point precision surprises in matching logic and is a common pattern in market systems.

Q: What is still not HFT-grade here?  
A: JSON serialization, general-purpose containers, allocator behavior, and kernel networking overhead are still major latency contributors.

Q: Why keep recent events in memory?  
A: Replay and debugging need fast local access; a ring buffer gives bounded memory and a predictable code path.

## How To Explain This Project In Interviews

Frame it as a system-design-meets-implementation project:

- You separated ingress from matching.
- You used a single-writer engine to avoid lock contention in the hot path.
- You built live state distribution over WebSocket.
- You added benchmarking and tests so performance claims are grounded.
- You can clearly say what would need to change for more serious trading infrastructure.

## Future Improvements

- Cancel order endpoint and order-id indexed lookup
- Per-symbol engine sharding
- Snapshot + incremental depth feed
- Redis Streams or Kafka-backed persistence
- Binary protocol and compressed market data updates
- Authenticated order entry
- More realistic synthetic benchmark profiles

## Known Limitations

- Redis integration is a placeholder hook rather than a full async stream writer
- The benchmark focuses on engine path performance, not end-to-end network latency
- Order cancellation and persistence recovery are not implemented yet
- The current engine uses standard containers rather than custom memory pools
