import { WebSocketServer } from "ws";
import { SerialPort } from "serialport";

const WS_PORT = 8080;
const SERIAL_PATH = "COM16";
const BAUD_RATE = 9600;

const port = new SerialPort({
  path: SERIAL_PATH,
  baudRate: BAUD_RATE,
  autoOpen: true
});

port.on("open", () => {
  console.log(`Serial port ${SERIAL_PATH} opened at ${BAUD_RATE} baud.`);
  // Default starting state: black background, white text
  port.write("MODE:DARK\n");
});

port.on("error", (err) => {
  console.error(`Serial port error on ${SERIAL_PATH}:`, err.message);
});

const wss = new WebSocketServer({ port: WS_PORT });
console.log(`Bridge WebSocket server listening on ws://localhost:${WS_PORT}`);

wss.on("connection", (ws) => {
  console.log("Host browser connected to bridge.");

  ws.on("message", (raw) => {
    const line = raw.toString().trim();
    if (!line) return;

    if (!port.isOpen) {
      console.warn(`Cannot write to ${SERIAL_PATH} (port not open): ${line}`);
      return;
    }

    const parts = line.split("|");
    if (parts.length >= 3 && parts[0] === "FLASH_WHITE") {
      const rawMode = parts[1].replace(/^MODE:/i, "").trim().toUpperCase();
      const mode = rawMode === "LIGHT" ? "LIGHT" : "DARK";
      const text = parts.slice(2).join("|").trim();
      if (!text) return;

      // 1. Flash white on round/category change or win ("yay!")
      // 2. Flip polarity: DARK = black bg + white text, LIGHT = white bg + black text
      // 3. Print category or "yay!" text
      port.write(`FLASH_WHITE\nMODE:${mode}\nTEXT:${text}\n`);
      console.log(`Sent to ${SERIAL_PATH}: FLASH_WHITE -> MODE:${mode} -> TEXT:${text}`);
      return;
    }

    port.write(line + "\n");
    console.log(`Sent to ${SERIAL_PATH}: ${line}`);
  });

  ws.on("close", () => {
    console.log("Host browser disconnected from bridge.");
  });
});