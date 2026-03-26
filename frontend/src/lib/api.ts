import type {
  EventEnvelope,
  HealthResponse,
  MetricsSnapshot,
  OrderBookSnapshot,
  OrderRequest,
  OrderSubmissionResult,
  Trade,
} from "../types/api";

async function request<T>(input: string, init?: RequestInit): Promise<T> {
  const response = await fetch(input, {
    headers: {
      "Content-Type": "application/json",
    },
    ...init,
  });

  if (!response.ok) {
    const payload = (await response.json().catch(() => null)) as { error?: string } | null;
    throw new Error(payload?.error ?? `Request failed with ${response.status}`);
  }

  return (await response.json()) as T;
}

export async function fetchHealth() {
  return request<HealthResponse>("/health");
}

export async function fetchOrderBook(symbol: string) {
  return request<{ orderbook: OrderBookSnapshot }>(`/api/orderbook?symbol=${encodeURIComponent(symbol)}`);
}

export async function fetchTrades(symbol: string, limit = 30) {
  return request<{ trades: Trade[] }>(
    `/api/trades?symbol=${encodeURIComponent(symbol)}&limit=${limit}`,
  );
}

export async function fetchMetrics() {
  return request<{ metrics: MetricsSnapshot }>("/api/metrics");
}

export async function fetchRecentEvents(limit = 100) {
  return request<{ events: EventEnvelope[] }>(`/api/events/recent?limit=${limit}`);
}

export async function fetchReplayEvents(limit = 100) {
  return request<{ events: EventEnvelope[] }>(`/api/events/replay?limit=${limit}`);
}

export async function submitOrder(order: OrderRequest) {
  return request<{ result: OrderSubmissionResult }>("/api/orders", {
    method: "POST",
    body: JSON.stringify(order),
  });
}
