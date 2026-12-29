#pragma once

const char INDEX_HTML[] = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>LED Strip Controller</title>
  <link rel="apple-touch-icon" sizes="180x180" href="/apple-touch-icon.png" />
  <meta name="apple-mobile-web-app-capable" content="yes" />
  <meta name="apple-mobile-web-app-title" content="LED Strip" />
  <meta name="apple-mobile-web-app-status-bar-style" content="black-translucent" />
  <style>
    :root {
      --bg: #121214;
      --card: #1e1e24;
      --text: #f4f4f6;
      --muted: #a1a1aa;
      --border: #2e2e38;
      --accent: #3b82f6;
    }

    * { box-sizing: border-box; }

    body {
      margin: 0;
      padding: 16px;
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
      background: var(--bg);
      color: var(--text);
      max-width: 480px;
      margin-inline: auto;
    }

    h1 {
      font-size: 1.35rem;
      margin: 4px 0 16px;
      text-align: center;
    }

    section {
      background: var(--card);
      border: 1px solid var(--border);
      border-radius: 14px;
      padding: 14px;
      margin-bottom: 14px;
    }

    h2 {
      font-size: 0.9rem;
      text-transform: uppercase;
      letter-spacing: 0.06em;
      color: var(--muted);
      margin: 0 0 12px;
      display: flex;
      justify-content: space-between;
      align-items: center;
    }

    .grid {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 10px;
    }

    .grid-2 {
      display: grid;
      grid-template-columns: repeat(2, 1fr);
      gap: 10px;
    }

    button {
      appearance: none;
      border: 1px solid rgba(255, 255, 255, 0.12);
      border-radius: 10px;
      padding: 14px 10px;
      font-size: 0.95rem;
      font-weight: 600;
      color: #fff;
      background: #2a2a35;
      cursor: pointer;
      touch-action: manipulation;
      transition: transform 0.08s ease, opacity 0.15s ease;
    }

    button:active {
      transform: scale(0.96);
    }

    .btn-off {
      width: 100%;
      background: #2b2b33;
      border-color: #444452;
      margin-bottom: 10px;
    }

    .swatch {
      text-shadow: 0 1px 3px rgba(0, 0, 0, 0.7);
    }

    .row {
      display: flex;
      align-items: center;
      gap: 10px;
      margin-bottom: 10px;
    }

    .custom-color-row {
      display: flex;
      align-items: center;
      gap: 10px;
      margin-top: 12px;
    }

    .custom-color-row input[type="color"] {
      width: 56px;
      flex-shrink: 0;
    }

    .custom-color-row button {
      flex: 1;
    }

    .picker-group {
      flex: 1;
      display: flex;
      flex-direction: column;
      gap: 4px;
      font-size: 0.8rem;
      color: var(--muted);
    }

    input[type="color"] {
      width: 100%;
      height: 44px;
      border: 1px solid var(--border);
      border-radius: 8px;
      background: none;
      padding: 2px;
      cursor: pointer;
    }

    input[type="range"] {
      width: 100%;
      height: 36px;
      accent-color: var(--accent);
      cursor: pointer;
    }

    .btn-primary {
      width: 100%;
      background: var(--accent);
      border-color: transparent;
    }

    .btn-flame {
      background: linear-gradient(135deg, #b91c1c, #ea580c);
    }

    .btn-aurora {
      background: linear-gradient(135deg, #059669, #2563eb);
    }

    #status {
      text-align: center;
      font-size: 0.85rem;
      color: var(--muted);
      padding: 8px;
      min-height: 1.5em;
    }
  </style>
</head>
<body>
  <h1>LED Strip</h1>

  <section>
    <h2>Solid Colors</h2>
    <button class="btn-off" onclick="sendCommand('c')">Turn Off</button>
    <div class="grid">
      <button class="swatch" style="background:#fff4e0; color:#111; text-shadow:none;" onclick="setSolid('fff4e0')">Warm</button>
      <button class="swatch" style="background:#ffffff; color:#111; text-shadow:none;" onclick="setSolid('ffffff')">White</button>
      <button class="swatch" style="background:#ff0000;" onclick="setSolid('ff0000')">Red</button>
      <button class="swatch" style="background:#ff6600;" onclick="setSolid('ff6600')">Orange</button>
      <button class="swatch" style="background:#ffff00; color:#111; text-shadow:none;" onclick="setSolid('ffff00')">Yellow</button>
      <button class="swatch" style="background:#00ff00; color:#111; text-shadow:none;" onclick="setSolid('00ff00')">Green</button>
      <button class="swatch" style="background:#00ffff; color:#111; text-shadow:none;" onclick="setSolid('00ffff')">Cyan</button>
      <button class="swatch" style="background:#0000ff;" onclick="setSolid('0000ff')">Blue</button>
      <button class="swatch" style="background:#ff00ff;" onclick="setSolid('ff00ff')">Purple</button>
    </div>
    <div class="custom-color-row">
      <input type="color" id="customColor" value="#ff8800" />
      <button class="btn-primary" onclick="setCustomSolid()">Set Custom Color</button>
    </div>
  </section>

  <section>
    <h2>
      <span>Brightness</span>
      <span id="brightnessVal">100%</span>
    </h2>
    <input
      type="range"
      id="brightnessSlider"
      min="5"
      max="255"
      value="255"
      oninput="onBrightnessInput(this.value)"
      onchange="sendBrightness(this.value)"
    />
  </section>

  <section>
    <h2>Gradient</h2>
    <div class="row">
      <label class="picker-group">
        Start Color
        <input type="color" id="gradStart" value="#ff0080" />
      </label>
      <label class="picker-group">
        End Color
        <input type="color" id="gradEnd" value="#0080ff" />
      </label>
    </div>
    <button class="btn-primary" onclick="setGradient()">Apply Gradient</button>
  </section>

  <section>
    <h2>Animations</h2>
    <div class="grid-2">
      <button class="btn-flame" onclick="startFlame()">Flame</button>
      <button class="btn-aurora" onclick="startAurora()">Aurora</button>
    </div>
  </section>

  <div id="status">Ready</div>

  <script>
    const BASE_URL = "";
    const LAST_PIXEL_HEX = "ef";
    const statusEl = document.getElementById("status");
    const sliderEl = document.getElementById("brightnessSlider");
    const brightnessValEl = document.getElementById("brightnessVal");
    let dimTimer = null;

    function stripHash(hex) {
      return hex.replace("#", "").toLowerCase();
    }

    function resetBrightnessUi() {
      sliderEl.value = 255;
      brightnessValEl.textContent = "100%";
    }

    async function sendCommand(cmd) {
      const url = `${BASE_URL}/?${cmd}`;
      statusEl.textContent = `Sending ${cmd}...`;
      try {
        const res = await fetch(url);
        if (!res.ok) throw new Error(`HTTP ${res.status}`);
        statusEl.textContent = `OK (${cmd})`;
      } catch (err) {
        statusEl.textContent = `Error: ${err.message}`;
      }
    }

    function onBrightnessInput(val) {
      const pct = Math.round((val / 255) * 100);
      brightnessValEl.textContent = `${pct}%`;
      clearTimeout(dimTimer);
      dimTimer = setTimeout(() => sendBrightness(val), 150);
    }

    function sendBrightness(val) {
      clearTimeout(dimTimer);
      const hex = Number(val).toString(16).padStart(2, "0");
      sendCommand(`d${hex}`);
    }

    function setSolid(hex) {
      resetBrightnessUi();
      sendCommand(`s${hex}`);
    }

    function setCustomSolid() {
      const hex = stripHash(document.getElementById("customColor").value);
      setSolid(hex);
    }

    function setGradient() {
      resetBrightnessUi();
      const start = stripHash(document.getElementById("gradStart").value);
      const end = stripHash(document.getElementById("gradEnd").value);
      sendCommand(`g00${LAST_PIXEL_HEX}${start}${end}`);
    }

    function startFlame() {
      resetBrightnessUi();
      sendCommand("f8080c0");
    }

    function startAurora() {
      resetBrightnessUi();
      sendCommand("b402000ff800040ff");
    }
  </script>
</body>
</html>
)rawliteral";
