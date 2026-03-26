import { defineConfig } from "vitest/config";
import react from "@vitejs/plugin-react";
export default defineConfig({
    plugins: [react()],
    server: {
        host: "0.0.0.0",
        port: 5173,
        proxy: {
            "/health": "http://localhost:8080",
            "/api": "http://localhost:8080",
            "/ws": {
                target: "ws://localhost:8080",
                ws: true,
            },
        },
    },
    test: {
        globals: true,
        environment: "jsdom",
        setupFiles: "./src/test/setupTests.ts",
    },
});
