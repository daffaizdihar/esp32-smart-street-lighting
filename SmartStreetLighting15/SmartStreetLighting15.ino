#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>

constexpr uint8_t LDR_PIN = 34;
constexpr int NIGHT_ADC = 2300;
constexpr int DAY_ADC = 2000;
constexpr uint32_t HOLD_MS = 10000;
constexpr uint32_t SAMPLE_MS = 50;
constexpr uint32_t DEMO_MS = 60000;
constexpr uint32_t DEMO_SPEED = 10;
constexpr int DEMO_NIGHT_ADC = 3431;
constexpr uint8_t PIR_PINS[] = {27, 26};
constexpr uint8_t LED_PINS[] = {25, 33};

enum Mode : uint8_t { Conventional, Adaptive, Coordinated, ModeCount };
const char *const MODE_NAMES[] = {"konvensional", "adaptif", "koordinasi"};
constexpr uint8_t BRIGHTNESS[] = {0, 30, 60, 100};
constexpr uint8_t POWER_W[] = {0, 14, 25, 40};
enum Level : uint8_t { Off, Dim, Neighbor, Full, LevelCount };

struct Frame {
  int adc = 0;
  bool motion[2] = {};
};

struct ZoneState {
  bool motion = false;
  bool hold = false;
  uint32_t holdStarted = 0;
};

struct Controller {
  int adc = 0;
  bool night = false;
  ZoneState zones[2];
  Level levels[ModeCount][2] = {};
};

struct DemoStep {
  uint32_t atMs;
  Frame frame;
};

constexpr DemoStep SCENARIO[] = {
  {    0, {1001, {false, false}}},
  { 4000, {1001, {true,  false}}},
  { 6000, {1001, {false, false}}},
  {10000, {DEMO_NIGHT_ADC, {false, false}}},
  {15000, {DEMO_NIGHT_ADC, {true,  false}}},
  {17000, {DEMO_NIGHT_ADC, {false, false}}},
  {23000, {DEMO_NIGHT_ADC, {false, true }}},
  {25000, {DEMO_NIGHT_ADC, {false, false}}},
  {42000, {DEMO_NIGHT_ADC, {true,  false}}},
  {44000, {DEMO_NIGHT_ADC, {false, false}}},
  {DEMO_MS, {1001, {false, false}}}
};

struct Demo {
  bool running = false;
  bool complete = false;
  uint32_t startedAt = 0;
  uint32_t elapsed = 0;
  uint8_t step = 0;
  Controller state;
  uint32_t lampMs[ModeCount][LevelCount] = {};
};

Controller live;
Demo demo;
Mode selectedMode = Coordinated;
Level displayed[2] = {};
WebServer web(80);
bool webStarted = false;
bool wasOnline = false;
uint32_t lastPoll = 0;
uint32_t lastReport = 0;

const char dashboard[] PROGMEM = R"HTML(<!doctype html>
<html lang="id"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Smart Street Lighting | Kelompok 15</title>
<style>
* {box-sizing:border-box} body {margin:0;background:#eff5f1;color:#183129;font:16px/1.5 system-ui,sans-serif}
main {max-width:55rem;margin:clamp(2rem,8vh,6rem) auto;padding:0 1.25rem} h1,h2,p {margin:0}
h1 {font-size:clamp(2rem,6vw,3.8rem);line-height:1.04;letter-spacing:-.045em} h2 {font-size:1.25rem}
header {margin-bottom:1.7rem} .caption {margin-top:.6rem;color:#446054}
#connection {margin:1rem 0;font-size:.9rem} .environment,.zone {background:white;border:1px solid #d3e1d8;border-radius:1rem;padding:1.25rem}
.environment {display:flex;flex-wrap:wrap;gap:.4rem 1.3rem;justify-content:space-between;margin-bottom:1rem;align-items:baseline}
.zones {display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,16rem),1fr));gap:1rem}
.level {font-size:3rem;font-weight:700;line-height:1.2;margin:.5rem 0;font-variant-numeric:tabular-nums}
progress {width:100%;height:.8rem;accent-color:#176547} .motion {margin-top:.75rem;color:#446054}
.compare {margin-top:1rem} .compare p {margin:.5rem 0;color:#446054}
table {width:100%;border-collapse:collapse;margin-top:.75rem;font-variant-numeric:tabular-nums}
th,td {padding:.45rem .2rem;border-bottom:1px solid #d3e1d8;text-align:right}
th:first-child,td:first-child {text-align:left}
</style>
<main>
  <header><h1>Smart Street Lighting</h1><p class="caption">Kelompok 15</p></header>
  <p id="connection" role="status">Menunggu data ESP32</p>
  <section class="environment" aria-label="Kondisi lingkungan">
    <strong id="scene">Kondisi lingkungan</strong><span id="ldr">LDR · —</span>
    <span id="strategy">Mode · —</span>
  </section>
  <div class="zones">
    <section class="zone" aria-labelledby="title-a"><h2 id="title-a">Zona A</h2>
      <p class="level" id="level-a">—</p><progress aria-label="Kecerahan zona A" id="bar-a" max="100" value="0"></progress>
      <p class="motion" id="motion-a">—</p></section>
    <section class="zone" aria-labelledby="title-b"><h2 id="title-b">Zona B</h2>
      <p class="level" id="level-b">—</p><progress aria-label="Kecerahan zona B" id="bar-b" max="100" value="0"></progress>
      <p class="motion" id="motion-b">—</p></section>
  </div>
  <section class="environment compare" aria-labelledby="energy-title">
    <div style="width:100%">
      <h2 id="energy-title">Estimasi energi demo 60 detik</h2>
      <p id="demo-status">Ketik D di Serial Monitor untuk menjalankan perbandingan.</p>
      <table id="energy" hidden>
        <thead><tr><th>Strategi</th><th>Energi (Wh)</th><th>Hemat</th></tr></thead>
        <tbody id="energy-rows"></tbody>
      </table>
      <p>Asumsi daya per lampu pada 0%, 30%, 60% dan 100% adalah 0, 14, 25 dan 40 W.</p>
    </div>
  </section>
</main>
<script>
const el = (id) => document.getElementById(id);
function updateZone(key, zone) {
  el('level-' + key).textContent = zone.brightness + '%';
  el('bar-' + key).value = zone.brightness;
  el('motion-' + key).textContent = zone.motion ? 'Gerakan terdeteksi' : 'Tidak ada gerakan';
}
const labels = {konvensional:'Konvensional', adaptif:'Adaptif lokal', koordinasi:'Antarzona'};
function updateEnergy(data) {
  const table = el('energy');
  table.hidden = !data.energy;
  el('demo-status').textContent = data.demo
    ? 'Demo berjalan · ' + (data.demoMs / 1000).toFixed(1) + ' / 60 detik'
    : (data.energy ? 'Hasil terakhir · penghematan terhadap mode konvensional' : 'Ketik D di Serial Monitor untuk menjalankan perbandingan.');
  if (!data.energy) return;
  const base = data.energy[0];
  const rows = data.energy.map((wh, index) => {
    const row = document.createElement('tr');
    const saved = base > 0 ? (base - wh) * 100 / base : 0;
    for (const value of [Object.values(labels)[index], wh.toFixed(4), saved.toFixed(2) + '%']) {
      const cell = row.insertCell();
      cell.textContent = value;
    }
    return row;
  });
  el('energy-rows').replaceChildren(...rows);
}
async function update() {
  try {
    const response = await fetch('/api/status', {cache: 'no-store', signal: AbortSignal.timeout(3000)});
    if (!response.ok) throw new Error('ESP32 tidak merespons');
    const data = await response.json();
    el('connection').textContent = 'Terhubung ke ESP32';
    el('scene').textContent = data.night ? 'Malam' : 'Siang';
    el('ldr').textContent = 'LDR · ' + data.ldr + ' / 4095 ADC';
    el('strategy').textContent = labels[data.mode] + (data.demo ? ' · Demo' : ' · Sensor langsung');
    updateZone('a', data.a);
    updateZone('b', data.b);
    updateEnergy(data);
  } catch (error) {
    el('connection').textContent = 'Sambungan terputus. Angka terakhir masih ditampilkan.';
  }
  setTimeout(update, 800);
}
update();
</script></html>)HTML";

bool updateController(Controller &state, const Frame &frame, uint32_t now) {
  const bool wasNight = state.night;
  state.adc = frame.adc;
  state.night = wasNight ? frame.adc > DAY_ADC : frame.adc >= NIGHT_ADC;
  bool changed = state.night != wasNight;
  for (uint8_t i = 0; i < 2; ++i) {
    ZoneState &zone = state.zones[i];
    const bool wasMotion = zone.motion;
    const bool wasHolding = zone.hold;
    zone.motion = frame.motion[i];
    if (!state.night || zone.motion) {
      zone.hold = false;
    } else if (wasNight && wasMotion) {
      zone.hold = true;
      zone.holdStarted = now;
    } else if (zone.hold && now - zone.holdStarted >= HOLD_MS) {
      zone.hold = false;
    }
    changed = changed || zone.motion != wasMotion || zone.hold != wasHolding;
  }
  for (uint8_t i = 0; i < 2; ++i) {
    const ZoneState &here = state.zones[i];
    const ZoneState &next = state.zones[1 - i];
    const bool active = here.motion || here.hold;
    const bool neighborActive = next.motion || next.hold;
    state.levels[Conventional][i] = state.night ? Full : Off;
    state.levels[Adaptive][i] = state.night ? (active ? Full : Dim) : Off;
    state.levels[Coordinated][i] = state.night ? (active ? Full : (neighborActive ? Neighbor : Dim)) : Off;
  }
  return changed;
}

void displayLevels(const Controller &state) {
  for (uint8_t i = 0; i < 2; ++i) {
    const Level level = state.levels[selectedMode][i];
    if (level != displayed[i]) {
      displayed[i] = level;
      analogWrite(LED_PINS[i], (255 * BRIGHTNESS[level] + 50) / 100);
    }
  }
}

void reportLive() {
  Serial.printf("MANUAL,%s,%s,ADC=%d,A=%u%%(%s),B=%u%%(%s)\n",
                MODE_NAMES[selectedMode], live.night ? "MALAM" : "SIANG", live.adc,
                static_cast<unsigned>(BRIGHTNESS[displayed[0]]), live.zones[0].motion ? "ON" : "OFF",
                static_cast<unsigned>(BRIGHTNESS[displayed[1]]), live.zones[1].motion ? "ON" : "OFF");
}

void reportDemoEvent() {
  const Controller &s = demo.state;
  Serial.printf("LOG,%lu,%d,%d,%d,%d,%d,%d,%u,%u,%u,%u,%u,%u\n",
                static_cast<unsigned long>(demo.elapsed), s.night, s.adc, s.zones[0].motion,
                s.zones[1].motion, s.zones[0].hold, s.zones[1].hold,
                static_cast<unsigned>(BRIGHTNESS[s.levels[Conventional][0]]),
                static_cast<unsigned>(BRIGHTNESS[s.levels[Conventional][1]]),
                static_cast<unsigned>(BRIGHTNESS[s.levels[Adaptive][0]]),
                static_cast<unsigned>(BRIGHTNESS[s.levels[Adaptive][1]]),
                static_cast<unsigned>(BRIGHTNESS[s.levels[Coordinated][0]]),
                static_cast<unsigned>(BRIGHTNESS[s.levels[Coordinated][1]]));
}

double energyWh(Mode mode) {
  double wattMs = 0;
  for (uint8_t level = 0; level < LevelCount; ++level) {
    wattMs += POWER_W[level] * demo.lampMs[mode][level];
  }
  return wattMs / 3600000.0;
}

void startDemo(uint32_t now) {
  demo = Demo{};
  demo.running = true;
  demo.startedAt = now;
  updateController(demo.state, SCENARIO[0].frame, 0);
  Serial.println("DEMO_BEGIN,60000ms,10x");
  Serial.println("POWER_W,0%=0,30%=14,60%=25,100%=40");
  Serial.println("LOG,t_ms,night,adc,pir_A,pir_B,hold_A,hold_B,konv_A,konv_B,lokal_A,lokal_B,koord_A,koord_B");
  reportDemoEvent();
  displayLevels(demo.state);
}

void finishDemo() {
  const double baseline = energyWh(Conventional);
  Serial.println("ENERGY,mode,off_s,dim_s,neighbor_s,full_s,Wh,saved_pct");
  for (uint8_t i = 0; i < ModeCount; ++i) {
    const uint32_t *duration = demo.lampMs[i];
    const double wh = energyWh(static_cast<Mode>(i));
    Serial.printf("ENERGY,%s,%.3f,%.3f,%.3f,%.3f,%.6f,%.2f\n", MODE_NAMES[i],
                  duration[Off] / 1000.0, duration[Dim] / 1000.0,
                  duration[Neighbor] / 1000.0, duration[Full] / 1000.0,
                  wh, (baseline - wh) * 100 / baseline);
  }
  Serial.println("DEMO_END");
  demo.complete = true;
  demo.running = false;
  displayLevels(live);
  reportLive();
}

void advanceDemo(uint32_t now) {
  const uint32_t advance = now - demo.startedAt;
  const uint32_t target = advance >= DEMO_MS / DEMO_SPEED ? DEMO_MS : advance * DEMO_SPEED;
  while (demo.elapsed + SAMPLE_MS <= target) {
    for (uint8_t mode = 0; mode < ModeCount; ++mode) {
      for (Level level : demo.state.levels[mode]) {
        demo.lampMs[mode][level] += SAMPLE_MS;
      }
    }
    demo.elapsed += SAMPLE_MS;
    const bool frameChanged = demo.elapsed == SCENARIO[demo.step + 1].atMs;
    if (frameChanged) ++demo.step;
    const bool changed = updateController(demo.state, SCENARIO[demo.step].frame, demo.elapsed);
    if (frameChanged || changed) reportDemoEvent();
  }
  displayLevels(demo.state);
  if (demo.elapsed == DEMO_MS) finishDemo();
}

void readCommand(uint32_t now) {
  while (Serial.available()) {
    const int command = Serial.read();
    if ((command == 'D' || command == 'd') && !demo.running) {
      startDemo(now);
    } else if (command >= '1' && command <= '3') {
      selectedMode = static_cast<Mode>(command - '1');
      displayLevels(demo.running ? demo.state : live);
      Serial.printf("MODE,%s\n", MODE_NAMES[selectedMode]);
      if (!demo.running) reportLive();
    }
  }
}

void sendStatus() {
  const Controller &s = demo.running ? demo.state : live;
  char energy[64] = "null";
  if (demo.complete) {
    snprintf(energy, sizeof(energy), "[%.6f,%.6f,%.6f]",
             energyWh(Conventional), energyWh(Adaptive), energyWh(Coordinated));
  }
  char data[320];
  snprintf(data, sizeof(data),
           "{\"ldr\":%d,\"night\":%s,\"a\":{\"brightness\":%u,\"motion\":%s},"
           "\"b\":{\"brightness\":%u,\"motion\":%s},\"mode\":\"%s\","
           "\"demo\":%s,\"demoMs\":%lu,\"energy\":%s}",
           s.adc, s.night ? "true" : "false",
           static_cast<unsigned>(BRIGHTNESS[displayed[0]]), s.zones[0].motion ? "true" : "false",
           static_cast<unsigned>(BRIGHTNESS[displayed[1]]), s.zones[1].motion ? "true" : "false",
           MODE_NAMES[selectedMode], demo.running ? "true" : "false",
           static_cast<unsigned long>(demo.elapsed), energy);
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", data);
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetPinAttenuation(LDR_PIN, ADC_11db);
  for (uint8_t i = 0; i < 2; ++i) {
    pinMode(PIR_PINS[i], INPUT);
    pinMode(LED_PINS[i], OUTPUT);
    analogWrite(LED_PINS[i], 0);
  }

  web.on("/", HTTP_GET, []() { web.send_P(200, "text/html; charset=utf-8", dashboard); });
  web.on("/api/status", HTTP_GET, sendStatus);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin("Wokwi-GUEST", "", 6);
  Serial.println("PJU Kelompok 15 | Koordinasi dua zona");
  Serial.println("Ketik D untuk demo. Mode LED: 1 konvensional, 2 adaptif, 3 koordinasi.");
}

void loop() {
  const uint32_t now = millis();
  if (now - lastPoll >= SAMPLE_MS) {
    lastPoll = now;
    const Frame frame{analogRead(LDR_PIN), {digitalRead(PIR_PINS[0]) == HIGH, digitalRead(PIR_PINS[1]) == HIGH}};
    const bool changed = updateController(live, frame, now);
    if (!demo.running) {
      displayLevels(live);
      if (changed || now - lastReport >= 1500) {
        lastReport = now;
        reportLive();
      }
    }
  }
  readCommand(now);
  if (demo.running) advanceDemo(now);

  const bool online = WiFi.status() == WL_CONNECTED;
  if (online && !wasOnline) {
    if (!webStarted) {
      web.begin();
      webStarted = true;
    }
    Serial.print("Dashboard HTTP aktif. IP ESP32: ");
    Serial.println(WiFi.localIP());
  }
  if (online) {
    web.handleClient();
  }
  wasOnline = online;
  delay(1);
}
