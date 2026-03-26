export default {
    content: ["./index.html", "./src/**/*.{ts,tsx}"],
    theme: {
        extend: {
            colors: {
                shell: "#06090f",
                panel: "#101826",
                ink: "#dfe8f3",
                accent: "#4dd0e1",
                danger: "#ff6b6b",
                success: "#31d0aa",
                amber: "#ffb454",
            },
            boxShadow: {
                glow: "0 0 0 1px rgba(77, 208, 225, 0.18), 0 18px 60px rgba(4, 9, 18, 0.45)",
            },
            fontFamily: {
                display: ["Space Grotesk", "sans-serif"],
                body: ["IBM Plex Sans", "sans-serif"],
            },
        },
    },
    plugins: [],
};
