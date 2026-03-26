import { formatPrice, formatTimestamp } from "../lib/format";
import { useMarketStore } from "../store/marketStore";
import { Panel } from "./Panel";

export function TradesPanel() {
  const trades = useMarketStore((state) => state.trades);

  return (
    <Panel
      title="Recent Trades"
      subtitle="Trade prints emitted from the matching engine, newest first."
      className="h-full"
    >
      <div className="space-y-2">
        {trades.length === 0 ? (
          <div className="rounded-2xl border border-dashed border-white/10 px-4 py-8 text-center text-sm text-slate-500">
            Waiting for the first match.
          </div>
        ) : (
          trades.map((trade) => (
            <div
              key={trade.trade_id}
              className="grid grid-cols-[auto_1fr_auto_auto] items-center gap-3 rounded-2xl border border-white/5 bg-white/[0.03] px-4 py-3"
            >
              <span
                className={`rounded-full px-2 py-1 text-xs font-semibold uppercase tracking-[0.16em] ${
                  trade.aggressor_side === "buy"
                    ? "bg-emerald-400/15 text-emerald-300"
                    : "bg-rose-400/15 text-rose-300"
                }`}
              >
                {trade.aggressor_side}
              </span>
              <div>
                <p className="text-sm font-medium text-white">{formatPrice(trade.price)}</p>
                <p className="text-xs text-slate-500">{trade.trade_id}</p>
              </div>
              <span className="text-sm text-slate-200">{trade.quantity}</span>
              <span className="text-xs text-slate-500">{formatTimestamp(trade.timestamp_ms)}</span>
            </div>
          ))
        )}
      </div>
    </Panel>
  );
}
