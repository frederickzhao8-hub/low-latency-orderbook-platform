import { DashboardPage } from "./pages/DashboardPage";
import { useMarketData } from "./hooks/useMarketData";

export default function App() {
  useMarketData();
  return <DashboardPage />;
}
