interface StatCardProps {
  label: string;
  value: string;
  detail: string;
  tone?: "default" | "success" | "danger" | "accent";
}

const toneClasses: Record<NonNullable<StatCardProps["tone"]>, string> = {
  default: "from-slate-500/15 to-slate-500/5 border-slate-500/20",
  success: "from-emerald-400/20 to-emerald-500/5 border-emerald-400/30",
  danger: "from-rose-400/20 to-rose-500/5 border-rose-400/30",
  accent: "from-cyan-400/20 to-cyan-500/5 border-cyan-400/30",
};

export function StatCard({
  label,
  value,
  detail,
  tone = "default",
}: StatCardProps) {
  return (
    <article
      className={`rounded-2xl border bg-gradient-to-br p-4 ${toneClasses[tone]}`}
    >
      <p className="text-xs uppercase tracking-[0.22em] text-slate-400">{label}</p>
      <p className="mt-3 font-display text-3xl font-semibold text-white">{value}</p>
      <p className="mt-2 text-sm text-slate-300">{detail}</p>
    </article>
  );
}
