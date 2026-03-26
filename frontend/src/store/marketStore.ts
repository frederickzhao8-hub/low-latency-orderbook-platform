import { create } from "zustand";
import type {
  EventEnvelope,
  HealthResponse,
  MetricsChartPoint,
  MetricsSnapshot,
  OrderBookSnapshot,
  Trade,
} from "../types/api";

type ConnectionState = "connecting" | "connected" | "disconnected";

interface MarketStore {
  symbol: string;
  connection: ConnectionState;
  health: HealthResponse | null;
  orderbook: OrderBookSnapshot | null;
  trades: Trade[];
  metrics: MetricsSnapshot | null;
  chartPoints: MetricsChartPoint[];
  recentEvents: EventEnvelope[];
  lastError: string | null;
  setSymbol: (symbol: string) => void;
  setConnection: (connection: ConnectionState) => void;
  setHealth: (health: HealthResponse) => void;
  setOrderbook: (snapshot: OrderBookSnapshot) => void;
  setTrades: (trades: Trade[]) => void;
  setMetrics: (metrics: MetricsSnapshot) => void;
  setRecentEvents: (events: EventEnvelope[]) => void;
  appendEvent: (event: EventEnvelope) => void;
  applyEvent: (event: EventEnvelope) => void;
  setError: (message: string | null) => void;
}

function pushChartPoint(
  points: MetricsChartPoint[],
  metrics: MetricsSnapshot,
): MetricsChartPoint[] {
  const next = [
    ...points,
    {
      time: new Date(metrics.last_update_ms).toLocaleTimeString([], {
        hour: "2-digit",
        minute: "2-digit",
        second: "2-digit",
      }),
      timestamp: metrics.last_update_ms,
      p95Latency: metrics.p95_latency_us,
      throughput: Number(metrics.current_orders_per_second.toFixed(2)),
      eventsPerSecond: Number(metrics.current_events_per_second.toFixed(2)),
    },
  ];

  return next.slice(-40);
}

export const useMarketStore = create<MarketStore>((set, get) => ({
  symbol: "DEMO",
  connection: "connecting",
  health: null,
  orderbook: null,
  trades: [],
  metrics: null,
  chartPoints: [],
  recentEvents: [],
  lastError: null,
  setSymbol: (symbol) => set({ symbol }),
  setConnection: (connection) => set({ connection }),
  setHealth: (health) => set({ health }),
  setOrderbook: (orderbook) => set({ orderbook }),
  setTrades: (trades) => set({ trades }),
  setMetrics: (metrics) =>
    set((state) => ({
      metrics,
      chartPoints: pushChartPoint(state.chartPoints, metrics),
    })),
  setRecentEvents: (recentEvents) => set({ recentEvents }),
  appendEvent: (event) =>
    set((state) => ({
      recentEvents: [event, ...state.recentEvents].slice(0, 200),
    })),
  applyEvent: (event) => {
    get().appendEvent(event);

    if (event.symbol !== get().symbol && event.symbol !== "") {
      return;
    }

    if (event.type === "order_book_updated") {
      set({ orderbook: event.payload as OrderBookSnapshot });
      return;
    }

    if (event.type === "trade_executed") {
      set((state) => ({
        trades: [event.payload as Trade, ...state.trades].slice(0, 40),
      }));
      return;
    }

    if (event.type === "metrics_updated") {
      get().setMetrics(event.payload as MetricsSnapshot);
    }
  },
  setError: (lastError) => set({ lastError }),
}));
