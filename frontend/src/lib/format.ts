export function formatPrice(value: number) {
  return value.toLocaleString(undefined, {
    minimumFractionDigits: 2,
    maximumFractionDigits: 2,
  });
}

export function formatCompact(value: number) {
  return new Intl.NumberFormat(undefined, {
    notation: "compact",
    maximumFractionDigits: 1,
  }).format(value);
}

export function formatLatency(value: number) {
  return `${value.toLocaleString()} us`;
}

export function formatTimestamp(timestamp: number) {
  return new Date(timestamp).toLocaleTimeString();
}

export function wsUrlFromLocation() {
  const protocol = window.location.protocol === "https:" ? "wss:" : "ws:";
  return `${protocol}//${window.location.host}/ws`;
}
