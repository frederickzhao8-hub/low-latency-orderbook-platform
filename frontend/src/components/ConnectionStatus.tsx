import { useMarketStore } from "../store/marketStore";

const dotTone = {
  connecting: "bg-amber-400",
  connected: "bg-emerald-400",
  disconnected: "bg-rose-400",
};

export function ConnectionStatus() {
  const connection = useMarketStore((state) => state.connection);
  const health = useMarketStore((state) => state.health);

  return (
    <div className="flex items-center gap-3 rounded-full border border-white/10 bg-white/5 px-4 py-2 text-sm text-slate-200">
      <span className={`h-2.5 w-2.5 rounded-full ${dotTone[connection]} shadow-[0_0_16px_currentColor]`} />
      <span className="capitalize">{connection}</span>
      <span className="text-slate-500">|</span>
      <span>{health?.status ?? "awaiting health"}</span>
    </div>
  );
}
