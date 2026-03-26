import type { ReactNode } from "react";

interface PanelProps {
  title: string;
  subtitle?: string;
  children: ReactNode;
  className?: string;
}

export function Panel({ title, subtitle, children, className = "" }: PanelProps) {
  return (
    <section className={`panel-shell rounded-3xl p-5 ${className}`}>
      <header className="mb-4 flex items-end justify-between gap-4">
        <div>
          <p className="font-display text-lg font-semibold text-white">{title}</p>
          {subtitle ? <p className="mt-1 text-sm text-slate-400">{subtitle}</p> : null}
        </div>
      </header>
      {children}
    </section>
  );
}
