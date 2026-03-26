import { fireEvent, render, screen, waitFor } from "@testing-library/react";
import { OrderEntryPanel } from "../components/OrderEntryPanel";
import { useMarketStore } from "../store/marketStore";

vi.mock("../lib/api", () => ({
  submitOrder: vi.fn().mockResolvedValue({
    result: {
      accepted: true,
      reason: "",
      order: {
        order_id: "O-1",
        symbol: "DEMO",
        side: "buy",
        price: 30000,
        quantity: 1,
        remaining: 1,
        sequence: 1,
        accepted_at_ms: 1,
      },
      trades: [],
      orderbook: {
        symbol: "DEMO",
        sequence: 1,
        bids: [],
        asks: [],
        best_bid: 0,
        best_ask: 0,
        spread: 0,
        mid_price: null,
        updated_at_ms: 1,
      },
      metrics: {
        p50_latency_us: 1,
        p95_latency_us: 2,
        p99_latency_us: 3,
        orders_processed: 1,
        trades_executed: 0,
        event_broadcast_count: 1,
        connected_websocket_clients: 0,
        current_orders_per_second: 1,
        current_events_per_second: 1,
        last_update_ms: 1,
      },
      processing_latency_us: 25,
    },
  }),
}));

describe("OrderEntryPanel", () => {
  beforeEach(() => {
    useMarketStore.setState({
      symbol: "DEMO",
      connection: "connected",
      health: null,
      orderbook: null,
      trades: [],
      metrics: null,
      chartPoints: [],
      recentEvents: [],
      lastError: null,
    });
  });

  it("shows validation for invalid quantity", async () => {
    render(<OrderEntryPanel />);

    fireEvent.change(screen.getByLabelText("Quantity"), {
      target: { value: "0" },
    });

    fireEvent.submit(screen.getByRole("button", { name: /submit buy order/i }).closest("form")!);

    expect(await screen.findByText(/price and quantity must both be positive/i)).toBeInTheDocument();
  });

  it("submits an order and shows success feedback", async () => {
    render(<OrderEntryPanel />);

    fireEvent.click(screen.getByRole("button", { name: /submit buy order/i }));

    await waitFor(() => {
      expect(screen.getByText(/accepted buy 1 @ 30000\.00 in 25 us/i)).toBeInTheDocument();
    });
  });
});
