import { useEffect } from "react";
import {
  fetchHealth,
  fetchMetrics,
  fetchOrderBook,
  fetchRecentEvents,
  fetchTrades,
} from "../lib/api";
import { wsUrlFromLocation } from "../lib/format";
import { useMarketStore } from "../store/marketStore";
import type { EventEnvelope } from "../types/api";

export function useMarketData() {
  const symbol = useMarketStore((state) => state.symbol);
  const setConnection = useMarketStore((state) => state.setConnection);
  const setHealth = useMarketStore((state) => state.setHealth);
  const setOrderbook = useMarketStore((state) => state.setOrderbook);
  const setTrades = useMarketStore((state) => state.setTrades);
  const setMetrics = useMarketStore((state) => state.setMetrics);
  const setRecentEvents = useMarketStore((state) => state.setRecentEvents);
  const applyEvent = useMarketStore((state) => state.applyEvent);
  const setError = useMarketStore((state) => state.setError);

  useEffect(() => {
    let cancelled = false;

    async function hydrate() {
      try {
        const [health, orderbook, trades, metrics, events] = await Promise.all([
          fetchHealth(),
          fetchOrderBook(symbol),
          fetchTrades(symbol, 30),
          fetchMetrics(),
          fetchRecentEvents(80),
        ]);

        if (cancelled) {
          return;
        }

        setHealth(health);
        setOrderbook(orderbook.orderbook);
        setTrades(trades.trades.reverse());
        setMetrics(metrics.metrics);
        setRecentEvents(events.events.reverse());
        setError(null);
      } catch (error) {
        if (!cancelled) {
          setError((error as Error).message);
        }
      }
    }

    hydrate();

    return () => {
      cancelled = true;
    };
  }, [setError, setHealth, setMetrics, setOrderbook, setRecentEvents, setTrades, symbol]);

  useEffect(() => {
    let socket: WebSocket | null = null;
    let reconnectTimer: number | undefined;
    let retry = 0;
    let stopped = false;

    const connect = () => {
      setConnection("connecting");
      socket = new WebSocket(wsUrlFromLocation());

      socket.onopen = () => {
        retry = 0;
        setConnection("connected");
      };

      socket.onmessage = (message) => {
        const payload = JSON.parse(message.data) as EventEnvelope;
        applyEvent(payload);
      };

      socket.onclose = () => {
        if (stopped) {
          return;
        }
        setConnection("disconnected");
        retry += 1;
        reconnectTimer = window.setTimeout(connect, Math.min(5000, retry * 750));
      };

      socket.onerror = () => {
        socket?.close();
      };
    };

    connect();

    return () => {
      stopped = true;
      if (reconnectTimer) {
        window.clearTimeout(reconnectTimer);
      }
      socket?.close();
    };
  }, [applyEvent, setConnection]);

  useEffect(() => {
    const timer = window.setInterval(async () => {
      try {
        const [health, metrics] = await Promise.all([fetchHealth(), fetchMetrics()]);
        setHealth(health);
        setMetrics(metrics.metrics);
      } catch {
        setConnection("disconnected");
      }
    }, 5000);

    return () => window.clearInterval(timer);
  }, [setConnection, setHealth, setMetrics]);
}
