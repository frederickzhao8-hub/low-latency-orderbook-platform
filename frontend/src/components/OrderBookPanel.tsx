import { useEffect, useMemo, useRef, useState } from "react";
import { formatPrice } from "../lib/format";
import { useMarketStore } from "../store/marketStore";
import type { PriceLevel } from "../types/api";
import { Panel } from "./Panel";

function BookSide({
  title,
  levels,
  tone,
}: {
  title: string;
  levels: PriceLevel[];
  tone: "buy" | "sell";
}) {
  const previous = useRef<Record<string, number>>({});
  const [changed, setChanged] = useState<string[]>([]);

  useEffect(() => {
    const changedKeys = levels
      .filter((level) => previous.current[level.price] !== level.quantity)
      .map((level) => String(level.price));
    previous.current = Object.fromEntries(levels.map((level) => [String(level.price), level.quantity]));
    setChanged(changedKeys);

    const timer = window.setTimeout(() => setChanged([]), 320);
    return () => window.clearTimeout(timer);
  }, [levels]);

  return (
    <div className="rounded-2xl border border-white/10 bg-slate-950/50 p-3">
      <div className="mb-3 flex items-center justify-between text-xs uppercase tracking-[0.18em] text-slate-400">
        <span>{title}</span>
        <span>Top 10</span>
      </div>

      <div className="space-y-2">
        {levels.length === 0 ? (
          <div className="rounded-xl border border-dashed border-white/10 px-4 py-5 text-center text-sm text-slate-500">
            No resting liquidity.
          </div>
        ) : (
          levels.map((level) => {
            const highlight = changed.includes(String(level.price));
            return (
              <div
                key={`${title}-${level.price}`}
                className={`grid grid-cols-[1fr_auto_auto] items-center gap-3 rounded-xl px-3 py-2 text-sm transition ${
                  highlight
                    ? tone === "buy"
                      ? "bg-emerald-400/15"
                      : "bg-rose-400/15"
                    : "bg-white/[0.03]"
                }`}
              >
                <span className={tone === "buy" ? "text-emerald-300" : "text-rose-300"}>
                  {formatPrice(level.price)}
                </span>
                <span className="text-right text-slate-200">{level.quantity}</span>
                <span className="text-right text-xs text-slate-500">{level.order_count} ord</span>
              </div>
            );
          })
        )}
      </div>
    </div>
  );
}

export function OrderBookPanel() {
  const orderbook = useMarketStore((state) => state.orderbook);

  const spreadLabel = useMemo(() => {
    if (!orderbook?.best_ask || !orderbook.best_bid) {
      return "--";
    }
    return formatPrice(orderbook.spread);
  }, [orderbook]);

  return (
    <Panel
      title="Live Order Book"
      subtitle="Aggregated price levels with top-of-book spread and flashing updates."
      className="h-full"
    >
      <div className="mb-4 grid gap-3 md:grid-cols-3">
        <div className="rounded-2xl border border-emerald-400/20 bg-emerald-500/10 px-4 py-3">
          <p className="text-xs uppercase tracking-[0.18em] text-emerald-200/80">Best Bid</p>
          <p className="mt-2 font-display text-2xl text-white">
            {orderbook?.best_bid ? formatPrice(orderbook.best_bid) : "--"}
          </p>
        </div>
        <div className="rounded-2xl border border-cyan-400/20 bg-cyan-500/10 px-4 py-3">
          <p className="text-xs uppercase tracking-[0.18em] text-cyan-100/80">Spread</p>
          <p className="mt-2 font-display text-2xl text-white">{spreadLabel}</p>
        </div>
        <div className="rounded-2xl border border-rose-400/20 bg-rose-500/10 px-4 py-3">
          <p className="text-xs uppercase tracking-[0.18em] text-rose-200/80">Best Ask</p>
          <p className="mt-2 font-display text-2xl text-white">
            {orderbook?.best_ask ? formatPrice(orderbook.best_ask) : "--"}
          </p>
        </div>
      </div>

      <div className="grid gap-4 lg:grid-cols-2">
        <BookSide title="Bids" levels={orderbook?.bids ?? []} tone="buy" />
        <BookSide title="Asks" levels={orderbook?.asks ?? []} tone="sell" />
      </div>
    </Panel>
  );
}
