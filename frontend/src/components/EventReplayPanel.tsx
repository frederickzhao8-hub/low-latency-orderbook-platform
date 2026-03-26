import { useEffect, useMemo, useState } from "react";
import { fetchReplayEvents } from "../lib/api";
import { formatPrice, formatTimestamp } from "../lib/format";
import { useMarketStore } from "../store/marketStore";
import type { EventEnvelope, MetricsSnapshot, OrderBookSnapshot, Trade } from "../types/api";
import { Panel } from "./Panel";

export function EventReplayPanel() {
  const storeEvents = useMarketStore((state) => state.recentEvents);
  const [events, setEvents] = useState<EventEnvelope[]>([]);
  const [cursor, setCursor] = useState(-1);
  const [playing, setPlaying] = useState(false);
  const [replayBook, setReplayBook] = useState<OrderBookSnapshot | null>(null);
  const [replayTrades, setReplayTrades] = useState<Trade[]>([]);
  const [replayMetrics, setReplayMetrics] = useState<MetricsSnapshot | null>(null);

  useEffect(() => {
    setEvents(storeEvents.slice().reverse());
  }, [storeEvents]);

  useEffect(() => {
    if (!playing || events.length === 0) {
      return;
    }

    const timer = window.setInterval(() => {
      setCursor((current) => {
        if (current >= events.length - 1) {
          setPlaying(false);
          return current;
        }
        return current + 1;
      });
    }, 650);

    return () => window.clearInterval(timer);
  }, [events.length, playing]);

  useEffect(() => {
    if (cursor < 0 || cursor >= events.length) {
      return;
    }

    const event = events[cursor];
    if (event.type === "order_book_updated") {
      setReplayBook(event.payload as OrderBookSnapshot);
    }

    if (event.type === "trade_executed") {
      setReplayTrades((current) => [event.payload as Trade, ...current].slice(0, 8));
    }

    if (event.type === "metrics_updated") {
      setReplayMetrics(event.payload as MetricsSnapshot);
    }
  }, [cursor, events]);

  async function handleReload() {
    const response = await fetchReplayEvents(100);
    setEvents(response.events);
    resetReplay();
  }

  function resetReplay() {
    setPlaying(false);
    setCursor(-1);
    setReplayBook(null);
    setReplayTrades([]);
    setReplayMetrics(null);
  }

  const currentEvent = cursor >= 0 ? events[cursor] : null;
  const completion = useMemo(() => {
    if (events.length === 0 || cursor < 0) {
      return 0;
    }
    return ((cursor + 1) / events.length) * 100;
  }, [cursor, events.length]);

  return (
    <Panel
      title="Event Replay"
      subtitle="Replay the recent event stream for debugging, demos, and interview walkthroughs."
    >
      <div className="mb-4 flex flex-wrap gap-3">
        <button
          onClick={handleReload}
          className="rounded-full border border-white/10 bg-white/5 px-4 py-2 text-sm text-white transition hover:bg-white/10"
        >
          Load Recent Events
        </button>
        <button
          onClick={() => setPlaying((value) => !value)}
          disabled={events.length === 0}
          className="rounded-full border border-cyan-400/25 bg-cyan-500/10 px-4 py-2 text-sm text-cyan-100 transition hover:bg-cyan-500/20 disabled:opacity-40"
        >
          {playing ? "Pause" : "Play"}
        </button>
        <button
          onClick={resetReplay}
          className="rounded-full border border-white/10 bg-white/5 px-4 py-2 text-sm text-white transition hover:bg-white/10"
        >
          Reset
        </button>
      </div>

      <div className="mb-5 h-2 overflow-hidden rounded-full bg-white/5">
        <div
          className="h-full rounded-full bg-gradient-to-r from-cyan-400 to-emerald-300 transition-all"
          style={{ width: `${completion}%` }}
        />
      </div>

      <div className="grid gap-4 xl:grid-cols-[1.4fr_1fr]">
        <div className="grid gap-4">
          <div className="rounded-2xl border border-white/10 bg-slate-950/50 p-4">
            <p className="text-sm font-medium text-white">Replay Snapshot</p>
            <div className="mt-4 grid gap-3 md:grid-cols-3">
              <div className="rounded-2xl border border-emerald-400/20 bg-emerald-500/10 px-4 py-3">
                <p className="text-xs uppercase tracking-[0.16em] text-emerald-200/80">Best Bid</p>
                <p className="mt-2 font-display text-2xl text-white">
                  {replayBook?.best_bid ? formatPrice(replayBook.best_bid) : "--"}
                </p>
              </div>
              <div className="rounded-2xl border border-cyan-400/20 bg-cyan-500/10 px-4 py-3">
                <p className="text-xs uppercase tracking-[0.16em] text-cyan-100/80">Event</p>
                <p className="mt-2 text-sm text-white">{currentEvent?.type ?? "idle"}</p>
              </div>
              <div className="rounded-2xl border border-rose-400/20 bg-rose-500/10 px-4 py-3">
                <p className="text-xs uppercase tracking-[0.16em] text-rose-200/80">Best Ask</p>
                <p className="mt-2 font-display text-2xl text-white">
                  {replayBook?.best_ask ? formatPrice(replayBook.best_ask) : "--"}
                </p>
              </div>
            </div>

            <div className="mt-4 grid gap-3 md:grid-cols-2">
              <ReplayList title="Replay Bids" levels={replayBook?.bids ?? []} />
              <ReplayList title="Replay Asks" levels={replayBook?.asks ?? []} />
            </div>
          </div>

          <div className="rounded-2xl border border-white/10 bg-slate-950/50 p-4">
            <p className="text-sm font-medium text-white">Replay Trades</p>
            <div className="mt-4 space-y-2">
              {replayTrades.length === 0 ? (
                <p className="text-sm text-slate-500">No replayed trades yet.</p>
              ) : (
                replayTrades.map((trade) => (
                  <div
                    key={`${trade.trade_id}-${trade.timestamp_ms}`}
                    className="grid grid-cols-[auto_1fr_auto] items-center gap-3 rounded-xl bg-white/[0.03] px-3 py-2"
                  >
                    <span className="text-xs uppercase tracking-[0.14em] text-slate-400">
                      {trade.aggressor_side}
                    </span>
                    <span className="text-sm text-white">
                      {formatPrice(trade.price)} x {trade.quantity}
                    </span>
                    <span className="text-xs text-slate-500">{formatTimestamp(trade.timestamp_ms)}</span>
                  </div>
                ))
              )}
            </div>
          </div>
        </div>

        <div className="rounded-2xl border border-white/10 bg-slate-950/50 p-4">
          <p className="text-sm font-medium text-white">Event Tape</p>
          {replayMetrics ? (
            <div className="mt-4 rounded-2xl border border-cyan-400/15 bg-cyan-500/10 px-4 py-3 text-sm text-cyan-50">
              p95 {replayMetrics.p95_latency_us} us | ops {replayMetrics.current_orders_per_second.toFixed(2)}
            </div>
          ) : null}
          <div className="mt-4 max-h-[28rem] space-y-2 overflow-y-auto pr-1">
            {events.length === 0 ? (
              <p className="text-sm text-slate-500">Load recent events to begin replay.</p>
            ) : (
              events.map((event, index) => (
                <div
                  key={`${event.sequence}-${index}`}
                  className={`rounded-xl border px-3 py-3 text-sm transition ${
                    index === cursor
                      ? "border-cyan-400/40 bg-cyan-500/12"
                      : "border-white/5 bg-white/[0.03]"
                  }`}
                >
                  <div className="flex items-center justify-between gap-4">
                    <span className="font-medium text-white">{event.type}</span>
                    <span className="text-xs text-slate-500">{formatTimestamp(event.timestamp_ms)}</span>
                  </div>
                  <p className="mt-1 text-xs text-slate-400">
                    seq {event.sequence} | {event.symbol}
                  </p>
                </div>
              ))
            )}
          </div>
        </div>
      </div>
    </Panel>
  );
}

function ReplayList({
  title,
  levels,
}: {
  title: string;
  levels: { price: number; quantity: number }[];
}) {
  return (
    <div className="rounded-2xl border border-white/10 bg-white/[0.03] p-3">
      <p className="mb-3 text-xs uppercase tracking-[0.16em] text-slate-400">{title}</p>
      <div className="space-y-2">
        {levels.length === 0 ? (
          <p className="text-sm text-slate-500">No data yet.</p>
        ) : (
          levels.slice(0, 5).map((level) => (
            <div
              key={`${title}-${level.price}`}
              className="flex items-center justify-between rounded-xl bg-slate-950/50 px-3 py-2 text-sm"
            >
              <span className="text-white">{formatPrice(level.price)}</span>
              <span className="text-slate-400">{level.quantity}</span>
            </div>
          ))
        )}
      </div>
    </div>
  );
}
