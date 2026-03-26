import { useState, type FormEvent } from "react";
import { submitOrder } from "../lib/api";
import { useMarketStore } from "../store/marketStore";
import type { OrderRequest } from "../types/api";
import { Panel } from "./Panel";

export function OrderEntryPanel() {
  const activeSymbol = useMarketStore((state) => state.symbol);
  const setSymbol = useMarketStore((state) => state.setSymbol);
  const [form, setForm] = useState<OrderRequest>({
    symbol: activeSymbol,
    side: "buy",
    price: 30000,
    quantity: 1,
  });
  const [submitting, setSubmitting] = useState(false);
  const [error, setError] = useState<string | null>(null);
  const [message, setMessage] = useState<string | null>(null);

  async function handleSubmit(event: FormEvent<HTMLFormElement>) {
    event.preventDefault();

    if (!form.symbol.trim()) {
      setError("Symbol is required.");
      return;
    }

    if (form.price <= 0 || form.quantity <= 0) {
      setError("Price and quantity must both be positive.");
      return;
    }

    setSubmitting(true);
    setError(null);
    setMessage(null);

    try {
      setSymbol(form.symbol);
      const response = await submitOrder(form);
      const result = response.result;
      setMessage(
        result.accepted
          ? `Accepted ${result.order.side.toUpperCase()} ${result.order.quantity} @ ${result.order.price.toFixed(2)} in ${result.processing_latency_us} us`
          : result.reason,
      );
    } catch (requestError) {
      setError((requestError as Error).message);
    } finally {
      setSubmitting(false);
    }
  }

  return (
    <Panel
      title="Live Order Entry"
      subtitle="Submit limit orders directly into the single-writer engine path."
      className="h-full"
    >
      <form className="space-y-4" onSubmit={handleSubmit}>
        <div className="grid gap-4 md:grid-cols-2">
          <label className="space-y-2 text-sm text-slate-300">
            <span>Symbol</span>
            <input
              aria-label="Symbol"
              value={form.symbol}
              onChange={(event) => setForm((current) => ({ ...current, symbol: event.target.value.toUpperCase() }))}
              className="w-full rounded-2xl border border-white/10 bg-slate-950/60 px-4 py-3 text-white outline-none transition focus:border-cyan-400/60"
            />
          </label>

          <label className="space-y-2 text-sm text-slate-300">
            <span>Side</span>
            <select
              aria-label="Side"
              value={form.side}
              onChange={(event) =>
                setForm((current) => ({ ...current, side: event.target.value as OrderRequest["side"] }))
              }
              className="w-full rounded-2xl border border-white/10 bg-slate-950/60 px-4 py-3 text-white outline-none transition focus:border-cyan-400/60"
            >
              <option value="buy">Buy</option>
              <option value="sell">Sell</option>
            </select>
          </label>

          <label className="space-y-2 text-sm text-slate-300">
            <span>Limit Price</span>
            <input
              aria-label="Limit Price"
              type="number"
              min="0.01"
              step="0.01"
              value={form.price}
              onChange={(event) =>
                setForm((current) => ({ ...current, price: Number(event.target.value) }))
              }
              className="w-full rounded-2xl border border-white/10 bg-slate-950/60 px-4 py-3 text-white outline-none transition focus:border-cyan-400/60"
            />
          </label>

          <label className="space-y-2 text-sm text-slate-300">
            <span>Quantity</span>
            <input
              aria-label="Quantity"
              type="number"
              min="1"
              step="1"
              value={form.quantity}
              onChange={(event) =>
                setForm((current) => ({ ...current, quantity: Number(event.target.value) }))
              }
              className="w-full rounded-2xl border border-white/10 bg-slate-950/60 px-4 py-3 text-white outline-none transition focus:border-cyan-400/60"
            />
          </label>
        </div>

        <button
          type="submit"
          disabled={submitting}
          className={`w-full rounded-2xl px-4 py-3 font-medium text-slate-950 transition ${
            form.side === "buy"
              ? "bg-emerald-300 hover:bg-emerald-200"
              : "bg-rose-300 hover:bg-rose-200"
          } disabled:cursor-not-allowed disabled:opacity-60`}
        >
          {submitting ? "Submitting..." : `Submit ${form.side === "buy" ? "Buy" : "Sell"} Order`}
        </button>
      </form>

      {error ? (
        <div className="mt-4 rounded-2xl border border-rose-400/20 bg-rose-500/10 px-4 py-3 text-sm text-rose-200">
          {error}
        </div>
      ) : null}

      {message ? (
        <div className="mt-4 rounded-2xl border border-emerald-400/20 bg-emerald-500/10 px-4 py-3 text-sm text-emerald-100">
          {message}
        </div>
      ) : null}
    </Panel>
  );
}
