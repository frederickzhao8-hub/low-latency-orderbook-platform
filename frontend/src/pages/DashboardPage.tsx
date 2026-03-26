import { ConnectionStatus } from "../components/ConnectionStatus";
import { EventReplayPanel } from "../components/EventReplayPanel";
import { MetricsChartsPanel } from "../components/MetricsChartsPanel";
import { OrderBookPanel } from "../components/OrderBookPanel";
import { OrderEntryPanel } from "../components/OrderEntryPanel";
import { StatCard } from "../components/StatCard";
import { TradesPanel } from "../components/TradesPanel";
import { formatCompact, formatLatency } from "../lib/format";
import { useMarketStore } from "../store/marketStore";

export function DashboardPage() {
  const symbol = useMarketStore((state) => state.symbol);
  const metrics = useMarketStore((state) => state.metrics);
  const lastError = useMarketStore((state) => state.lastError);
  const orderbook = useMarketStore((state) => state.orderbook);
  const connection = useMarketStore((state) => state.connection);

  return (
    <main className="grid-overlay min-h-screen px-4 py-6 text-ink sm:px-6 lg:px-8">
      <div className="mx-auto max-w-[1600px]">
        <header className="mb-8 flex flex-col gap-4 xl:flex-row xl:items-end xl:justify-between">
          <div>
            <p className="text-sm uppercase tracking-[0.34em] text-cyan-200/75">
              low-latency-orderbook-platform
            </p>
            <h1 className="mt-3 font-display text-4xl font-semibold text-white md:text-5xl">
              Real-time market data and matching engine simulator
            </h1>
            <p className="mt-3 max-w-3xl text-slate-300">
              Single-writer order processing, live WebSocket fan-out, recent event replay, and latency-aware instrumentation in a portfolio-ready full-stack system.
            </p>
          </div>
          <ConnectionStatus />
        </header>

        {lastError ? (
          <div className="mb-6 rounded-3xl border border-rose-400/20 bg-rose-500/10 px-5 py-4 text-sm text-rose-100">
            {lastError}
          </div>
        ) : null}

        <section className="mb-6 grid gap-4 md:grid-cols-2 xl:grid-cols-5">
          <StatCard
            label="System Health"
            value={connection === "connected" ? "Live" : "Degraded"}
            detail={`Tracking ${symbol} with sequence ${orderbook?.sequence ?? 0}`}
            tone={connection === "connected" ? "success" : "danger"}
          />
          <StatCard
            label="Throughput"
            value={formatCompact(metrics?.current_orders_per_second ?? 0)}
            detail="Orders processed per second"
            tone="accent"
          />
          <StatCard
            label="Latency p50"
            value={formatLatency(metrics?.p50_latency_us ?? 0)}
            detail="Median end-to-end engine latency"
          />
          <StatCard
            label="Latency p95"
            value={formatLatency(metrics?.p95_latency_us ?? 0)}
            detail="Tail latency under mixed order flow"
            tone="accent"
          />
          <StatCard
            label="Clients"
            value={String(metrics?.connected_websocket_clients ?? 0)}
            detail="Connected real-time subscribers"
          />
        </section>

        <section className="grid gap-6 xl:grid-cols-[420px_1.2fr_0.9fr]">
          <OrderEntryPanel />
          <OrderBookPanel />
          <TradesPanel />
        </section>

        <section className="mt-6">
          <MetricsChartsPanel />
        </section>

        <section className="mt-6">
          <EventReplayPanel />
        </section>
      </div>
    </main>
  );
}
