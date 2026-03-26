import {
  CartesianGrid,
  Line,
  LineChart,
  ResponsiveContainer,
  Tooltip,
  XAxis,
  YAxis,
} from "recharts";
import { useMarketStore } from "../store/marketStore";
import type { MetricsChartPoint } from "../types/api";
import { Panel } from "./Panel";

export function MetricsChartsPanel() {
  const data = useMarketStore((state) => state.chartPoints);

  return (
    <Panel
      title="Latency & Throughput"
      subtitle="Rolling view of p95 latency, order throughput, and event fan-out."
    >
      <div className="grid gap-6 xl:grid-cols-3">
        <ChartCard
          title="p95 Latency"
          dataKey="p95Latency"
          color="#4dd0e1"
          data={data}
        />
        <ChartCard
          title="Orders / Sec"
          dataKey="throughput"
          color="#31d0aa"
          data={data}
        />
        <ChartCard
          title="Events / Sec"
          dataKey="eventsPerSecond"
          color="#ffb454"
          data={data}
        />
      </div>
    </Panel>
  );
}

function ChartCard({
  title,
  dataKey,
  color,
  data,
}: {
  title: string;
  dataKey: "p95Latency" | "throughput" | "eventsPerSecond";
  color: string;
  data: MetricsChartPoint[];
}) {
  return (
    <div className="rounded-2xl border border-white/10 bg-slate-950/50 p-3">
      <p className="mb-3 text-sm font-medium text-slate-200">{title}</p>
      <div className="h-52">
        <ResponsiveContainer width="100%" height="100%">
          <LineChart data={data}>
            <CartesianGrid stroke="rgba(148, 163, 184, 0.12)" strokeDasharray="3 3" />
            <XAxis dataKey="time" tick={{ fill: "#94a3b8", fontSize: 11 }} />
            <YAxis tick={{ fill: "#94a3b8", fontSize: 11 }} />
            <Tooltip
              contentStyle={{
                background: "rgba(8, 15, 24, 0.95)",
                border: "1px solid rgba(148, 163, 184, 0.15)",
                borderRadius: "14px",
              }}
            />
            <Line
              type="monotone"
              dataKey={dataKey}
              stroke={color}
              strokeWidth={2.5}
              dot={false}
              isAnimationActive={false}
            />
          </LineChart>
        </ResponsiveContainer>
      </div>
    </div>
  );
}
