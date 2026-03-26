export type Side = "buy" | "sell";

export interface HealthResponse {
  status: string;
  service: string;
  timestamp_ms: number;
}

export interface PriceLevel {
  price: number;
  quantity: number;
  order_count: number;
}

export interface OrderBookSnapshot {
  symbol: string;
  sequence: number;
  bids: PriceLevel[];
  asks: PriceLevel[];
  best_bid: number;
  best_ask: number;
  spread: number;
  mid_price: number | null;
  updated_at_ms: number;
}

export interface Trade {
  trade_id: string;
  symbol: string;
  buy_order_id: string;
  sell_order_id: string;
  price: number;
  quantity: number;
  aggressor_side: Side;
  sequence: number;
  timestamp_ms: number;
}

export interface MetricsSnapshot {
  p50_latency_us: number;
  p95_latency_us: number;
  p99_latency_us: number;
  orders_processed: number;
  trades_executed: number;
  event_broadcast_count: number;
  connected_websocket_clients: number;
  current_orders_per_second: number;
  current_events_per_second: number;
  last_update_ms: number;
}

export interface OrderSummary {
  order_id: string;
  symbol: string;
  side: Side;
  price: number;
  quantity: number;
  remaining: number;
  sequence: number;
  accepted_at_ms: number;
}

export interface OrderSubmissionResult {
  accepted: boolean;
  reason: string;
  order: OrderSummary;
  trades: Trade[];
  orderbook: OrderBookSnapshot;
  metrics: MetricsSnapshot;
  processing_latency_us: number;
}

export interface CancelOrderRequest {
  symbol: string;
  orderId: string;
}

export interface OrderCancellationResult {
  cancelled: boolean;
  reason: string;
  order: OrderSummary;
  orderbook: OrderBookSnapshot;
  metrics: MetricsSnapshot;
  processing_latency_us: number;
}

export interface OrderRequest {
  symbol: string;
  side: Side;
  price: number;
  quantity: number;
}

export interface EventEnvelope<T = unknown> {
  sequence: number;
  type:
    | "order_accepted"
    | "order_rejected"
    | "order_cancelled"
    | "order_book_updated"
    | "trade_executed"
    | "metrics_updated";
  symbol: string;
  timestamp_ms: number;
  payload: T;
}

export interface MetricsChartPoint {
  time: string;
  timestamp: number;
  p95Latency: number;
  throughput: number;
  eventsPerSecond: number;
}
