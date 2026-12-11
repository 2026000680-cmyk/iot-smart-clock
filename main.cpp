#include <Arduino.h>
#include <DHT.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>
#include <LiquidCrystal_I2C.h>
#include <WiFiClient.h>
#include <Wire.h>
#include <time.h>

// ================= 사용자 설정 확인 =================
const char *WIFI_SSID = "SK_1AA6_2.4G";
const char *WIFI_PASS = "IINAD@2871";
#define DHTPIN D6 // DHT11 데이터 핀
#define DHTTYPE DHT11
#define BUZZER_PIN D5 // 부저 핀
#define BUZZER_VOL 20 // 부저 음량 (0~128, 숫자 낮을수록 조용함)
// ====================================================

LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHTPIN, DHTTYPE);
ESP8266WebServer server(80);

// 상태 변수
float curTemp = 0.0, curHumi = 0.0;
bool sensorValid = false;
String extWeather = "Clear 12C";
bool use24H = true;
bool chimeEnabled = true;
bool tempAlertEnabled = false;
float tempLimit = 30.0;
bool tempAlertTriggered = false;

// 알람 변수
bool alarmEnabled = false;
int alarmHour = 7, alarmMin = 30;
int alarmMelody = 0;
bool alarmRinging = false;
unsigned long alarmStartMillis = 0;
int lastAlarmMin = -1;
int lastChimeHour = -1;

// 뽀모도로 타이머 변수
bool pomoRunning = false;
unsigned long pomoEndMillis = 0;
String pomoLabel = "FOCUS";

// 디데이 & 야간 소등 변수
bool ddayEnabled = false;
String ddayTitle = "EXAM";
String ddayDate = "2026-12-25";
bool nightOffEnabled = false;
int nightStart = 23, nightEnd = 7;
bool manualBacklight = true;

// LCD 모드 (0: 기본 시계+온습도, 1: 날씨/디데이 교대, 2: 사용자 문구)
int lcdMode = 0;
String customLine1 = "";
String customLine2 = "";

unsigned long lastSensorMillis = 0;
unsigned long lastLcdMillis = 0;
unsigned long lastWeatherMillis = 0;

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ko">

<head>
    <meta charset="UTF-8" />
    <meta name="viewport" content="width=device-width, initial-scale=1.0" />
    <title>ESP8266 스마트 IoT 탁상시계 올인원 제어판</title>
    <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
    <style>
        * {
            box-sizing: border-box;
            margin: 0;
            padding: 0;
            font-family: 'Malgun Gothic', -apple-system, sans-serif;
        }

        body {
            background: #0f172a;
            color: #e2e8f0;
            padding: 20px;
        }

        .container {
            max-width: 1100px;
            margin: 0 auto;
        }

        h1 {
            color: #38bdf8;
            font-size: 1.5rem;
            margin-bottom: 16px;
        }

        .card {
            background: #1e293b;
            border: 1px solid #334155;
            border-radius: 12px;
            padding: 18px;
            margin-bottom: 16px;
        }

        .card h2 {
            font-size: 1.05rem;
            color: #f8fafc;
            border-bottom: 1px solid #334155;
            padding-bottom: 10px;
            margin-bottom: 14px;
        }

        .conn-bar {
            display: flex;
            gap: 10px;
            align-items: center;
        }

        .conn-bar input {
            flex: 1;
            background: #0f172a;
            border: 1px solid #475569;
            color: #fff;
            padding: 10px 14px;
            border-radius: 8px;
            font-size: 1rem;
        }

        .btn {
            border: none;
            border-radius: 8px;
            padding: 10px 16px;
            font-weight: 700;
            cursor: pointer;
            color: #fff;
            font-size: 0.9rem;
            transition: 0.15s;
        }

        .btn:active {
            transform: scale(0.97);
        }

        .btn-blue {
            background: #0284c7;
        }

        .btn-green {
            background: #16a34a;
        }

        .btn-red {
            background: #dc2626;
        }

        .btn-purple {
            background: #7c3aed;
        }

        .btn-orange {
            background: #ea580c;
        }

        .btn-gray {
            background: #475569;
        }

        .badge {
            padding: 6px 12px;
            border-radius: 20px;
            font-size: 0.85rem;
            font-weight: 700;
            background: #475569;
        }

        .badge.ok {
            background: #15803d;
            color: #dcfce7;
        }

        .grid-4 {
            display: grid;
            grid-template-columns: repeat(4, 1fr);
            gap: 12px;
        }

        .stat-box {
            background: #0f172a;
            border: 1px solid #334155;
            border-radius: 10px;
            padding: 16px;
            text-align: center;
        }

        .stat-label {
            font-size: 0.8rem;
            color: #94a3b8;
            margin-bottom: 6px;
        }

        .stat-val {
            font-size: 1.45rem;
            font-weight: 800;
            color: #38bdf8;
        }

        .stat-sub {
            font-size: 0.8rem;
            color: #4ade80;
            margin-top: 6px;
        }

        .grid-2 {
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 16px;
        }

        .row {
            display: flex;
            gap: 8px;
            align-items: center;
            flex-wrap: wrap;
            margin-bottom: 10px;
        }

        input,
        select {
            background: #0f172a;
            border: 1px solid #475569;
            color: #fff;
            padding: 8px 10px;
            border-radius: 8px;
            font-size: 0.9rem;
        }

        .chart-wrap {
            height: 210px;
        }

        @media (max-width: 800px) {

            .grid-4,
            .grid-2 {
                grid-template-columns: 1fr;
            }
        }
    </style>
</head>

<body>
    <div class="container">
        <h1>ESP8266 스마트 IoT 탁상시계 올인원 제어판</h1>

        <div class="card" style="border-left:4px solid #38bdf8">
            <h2>사용 설명 도움말</h2>
            <p style="font-size:.88rem;line-height:1.6;color:#cbd5e1">
                1. <b>연결:</b> LCD에 표시된 IP 입력 후 [연결 및 동기화] 클릭<br>
                2. <b>모니터링:</b> 실시간 시각, 실내 온습도·쾌적도, 외부 날씨 및 변화 그래프 확인<br>
                3. <b>제어:</b> 멜로디 알람, 뽀모도로 타이머, 디데이, 야간 절전 및 LCD 문구 원격 출력
            </p>
        </div>

        <div class="card conn-bar">
            <input type="text" id="ipInput" value="" placeholder="NodeMCU IP 입력" />
            <button class="btn btn-blue" onclick="connectBoard()">연결 및 동기화</button>
            <span id="connBadge" class="badge">대기 중</span>
        </div>

        <div class="card">
            <h2>실시간 통합 상태 (날짜/시각 · 실내 쾌적도 · 외부 날씨 · 디데이)</h2>
            <div class="grid-4">
                <div class="stat-box">
                    <div class="stat-label" id="dateVal">----/--/--</div>
                    <div class="stat-val" id="timeVal">--:--:--</div>
                </div>
                <div class="stat-box">
                    <div class="stat-label">실내 온습도 / 쾌적도</div>
                    <div class="stat-val" id="thVal">--°C / --%</div>
                    <div class="stat-sub" id="comfortVal">실내 쾌적도: 측정 대기</div>
                </div>
                <div class="stat-box">
                    <div class="stat-label">서울 외부 날씨 (API)</div>
                    <div class="stat-val" id="weatherVal" style="font-size:1.15rem;">수신중</div>
                    <div class="stat-sub">실시간 기상 동기화</div>
                </div>
                <div class="stat-box">
                    <div class="stat-label" id="ddayLabel">D-Day (EXAM)</div>
                    <div class="stat-val" id="ddayVal">OFF</div>
                </div>
            </div>
        </div>

        <div class="card">
            <h2>실시간 실내 온도 · 습도 추이 그래프 (10초 간격 기록)</h2>
            <div class="chart-wrap"><canvas id="thChart"></canvas></div>
        </div>

        <div class="grid-2">
            <div class="card">
                <h2>멜로디 알람 원격 제어</h2>
                <div class="row">
                    <input type="time" id="alarmTime" value="07:30" />
                    <select id="alarmMelody">
                        <option value="0">기본 비프음</option>
                        <option value="1">상승 멜로디</option>
                        <option value="2">학교종 멜로디</option>
                    </select>
                    <button class="btn btn-gray" onclick="previewAlarm()">미리듣기</button>
                </div>
                <div class="row">
                    <button class="btn btn-green" onclick="setAlarm(1)">알람 켜기</button>
                    <button class="btn btn-gray" onclick="setAlarm(0)">끄기</button>
                    <span id="alarmStatus" style="font-weight:700; margin:0 8px;">상태: OFF</span>
                    <button class="btn btn-red" onclick="stopAlarm()">울리는 알람 끄기</button>
                </div>
            </div>

            <div class="card">
                <h2>뽀모도로 집중 타이머 (LCD 카운트다운)</h2>
                <div class="row">
                    <button class="btn btn-purple" onclick="setPomo(25)">25분 집중 시작</button>
                    <button class="btn btn-green" onclick="setPomo(5)">5분 휴식 시작</button>
                    <button class="btn btn-red" onclick="setPomo(0)">중지</button>
                </div>
                <div class="row" style="margin-top:12px;">
                    <span>남은 시간: <strong id="pomoVal" style="color:#38bdf8;">대기 중</strong></span>
                </div>
            </div>
        </div>

        <div class="grid-2">
            <div class="card">
                <h2>디데이(D-Day) &amp; 야간 LCD 자동 절전</h2>
                <div class="row">
                    <input type="text" id="ddayTitle" value="EXAM" style="width:90px;" />
                    <input type="date" id="ddayDate" value="2026-12-25" />
                    <button class="btn btn-blue" onclick="setDday(1)">디데이 ON</button>
                    <button class="btn btn-gray" onclick="setDday(0)">OFF</button>
                </div>
                <div class="row">
                    <span>야간소등:</span>
                    <input type="number" id="nightStart" value="23" min="0" max="23" style="width:55px;" /> 시 ~
                    <input type="number" id="nightEnd" value="7" min="0" max="23" style="width:55px;" /> 시
                    <button class="btn btn-orange" id="nightBtn" onclick="toggleNight()">절전 OFF</button>
                </div>
            </div>

            <div class="card">
                <h2>시계 표시 형식 &amp; 고온 경고 알림</h2>
                <div class="row">
                    <button class="btn btn-blue" id="h24Btn" onclick="toggle24H()">12/24시간제 (24H)</button>
                    <button class="btn btn-blue" id="chimeBtn" onclick="toggleChime()">정각 알림 (ON)</button>
                </div>
                <div class="row">
                    <span>고온 경고 기준:</span>
                    <input type="number" id="tempLimit" value="30" style="width:65px;" /> °C
                    <button class="btn btn-orange" id="talertBtn" onclick="toggleTempAlert()">경고 OFF</button>
                </div>
            </div>
        </div>

        <div class="card">
            <h2>1602 LCD 디스플레이 모드 및 원격 제어</h2>
            <div class="row">
                <button class="btn btn-green" onclick="setLcdMode(0)">모드1: 날짜/시계 + 실내온습도</button>
                <button class="btn btn-purple" onclick="setLcdMode(1)">모드2: 외부날씨/디데이 교대표시</button>
                <button class="btn btn-orange" onclick="sendCmd('/device?bl=1')">백라이트 수동 ON/OFF</button>
                <button class="btn btn-gray" onclick="sendCmd('/device?weather=1')">외부날씨 새로고침</button>
            </div>
            <div class="row" style="margin-top:8px;">
                <input type="text" id="line1" maxlength="16" placeholder="첫째 줄 문구 (영문/숫자 16자)" style="flex:1;" />
                <input type="text" id="line2" maxlength="16" placeholder="둘째 줄 문구 (영문/숫자 16자)" style="flex:1;" />
                <button class="btn btn-blue" onclick="sendCustomText()">사용자 문구 출력</button>
            </div>
        </div>
    </div>

    <script>
        let baseUrl = '';
        let pollTimer = null;
        let lastChartTime = 0;
        let state = { use24H: true, chimeEnabled: true, tempAlertEnabled: false, nightOffEnabled: false };

        const ctx = document.getElementById('thChart').getContext('2d');
        const thChart = new Chart(ctx, {
            type: 'line',
            data: {
                labels: [],
                datasets: [
                    { label: '온도 (°C)', data: [], borderColor: '#f97316', tension: 0.3 },
                    { label: '습도 (%)', data: [], borderColor: '#38bdf8', tension: 0.3 }
                ]
            },
            options: {
                responsive: true, maintainAspectRatio: false,
                scales: {
                    x: { ticks: { color: '#94a3b8' }, grid: { color: '#334155' } },
                    y: { ticks: { color: '#94a3b8' }, grid: { color: '#334155' } }
                },
                plugins: { legend: { labels: { color: '#e2e8f0' } } }
            }
        });

        function getComfort(t, h) {
            if (t >= 20 && t <= 26 && h >= 35 && h <= 60) return '쾌적함 (최적)';
            if (t > 26) return '다소 더움';
            if (t < 20) return '다소 쌀쌀함';
            return '건조/습함 주의';
        }

        function connectBoard() {
            const ip = document.getElementById('ipInput').value.trim();
            if (!ip) return;
            baseUrl = ip.startsWith('http') ? ip : 'http://' + ip;
            lastChartTime = 0;
            if (pollTimer) clearInterval(pollTimer);
            fetchStatus();
            pollTimer = setInterval(fetchStatus, 1500);
        }

        async function sendCmd(path) {
            if (!baseUrl) { alert('먼저 연결 및 동기화 버튼을 눌러주세요.'); return; }
            try {
                await fetch(baseUrl + path);
                setTimeout(fetchStatus, 200);
            } catch (e) { console.error(e); }
        }

        async function fetchStatus() {
            if (!baseUrl) return;
            try {
                const res = await fetch(baseUrl + '/status');
                const d = await res.json();
                state = d;

                const badge = document.getElementById('connBadge');
                badge.textContent = '연결됨';
                badge.className = 'badge ok';

                document.getElementById('dateVal').textContent = d.date;
                document.getElementById('timeVal').textContent = d.time;
                document.getElementById('thVal').textContent = `${d.temp.toFixed(1)}°C / ${d.humi}%`;
                document.getElementById('comfortVal').textContent = `실내 쾌적도: ${getComfort(d.temp, d.humi)}`;
                document.getElementById('weatherVal').textContent = d.weather || 'Clear';

                const title = document.getElementById('ddayTitle').value || 'EXAM';
                document.getElementById('ddayLabel').textContent = `D-Day (${title})`;
                document.getElementById('ddayVal').textContent = d.ddayEnabled
                    ? (d.ddayDays >= 0 ? `D-${d.ddayDays}` : `D+${Math.abs(d.ddayDays)}`)
                    : 'OFF';

                const alarmEl = document.getElementById('alarmStatus');
                alarmEl.textContent = d.alarmRinging ? '상태: 울리는 중!' : (d.alarmEnabled ? '상태: ON' : '상태: OFF');
                alarmEl.style.color = d.alarmEnabled ? '#4ade80' : '#94a3b8';

                if (d.pomoRunning) {
                    const m = String(Math.floor(d.pomoRemain / 60)).padStart(2, '0');
                    const s = String(d.pomoRemain % 60).padStart(2, '0');
                    document.getElementById('pomoVal').textContent = `${m}:${s}`;
                } else {
                    document.getElementById('pomoVal').textContent = '대기 중';
                }

                document.getElementById('h24Btn').textContent = `12/24시간제 (${d.use24H ? '24H' : '12H'})`;
                document.getElementById('chimeBtn').textContent = `정각 알림 (${d.chimeEnabled ? 'ON' : 'OFF'})`;
                document.getElementById('talertBtn').textContent = `경고 ${d.tempAlertEnabled ? 'ON' : 'OFF'}`;
                document.getElementById('nightBtn').textContent = `절전 ${d.nightOffEnabled ? 'ON' : 'OFF'}`;

                const now = Date.now();
                if (now - lastChartTime >= 10000) {
                    lastChartTime = now;
                    thChart.data.labels.push(d.time);
                    thChart.data.datasets[0].data.push(d.temp);
                    thChart.data.datasets[1].data.push(d.humi);
                    if (thChart.data.labels.length > 20) {
                        thChart.data.labels.shift();
                        thChart.data.datasets[0].data.shift();
                        thChart.data.datasets[1].data.shift();
                    }
                    thChart.update('none');
                }
            } catch (e) {
                const badge = document.getElementById('connBadge');
                badge.textContent = '연결 끊김';
                badge.className = 'badge';
            }
        }

        function setAlarm(on) {
            const t = document.getElementById('alarmTime').value.split(':');
            const mel = document.getElementById('alarmMelody').value;
            sendCmd(`/alarm?on=${on}&h=${parseInt(t[0])}&m=${parseInt(t[1])}&melody=${mel}`);
        }
        function previewAlarm() {
            const mel = document.getElementById('alarmMelody').value;
            sendCmd(`/alarm?preview=1&melody=${mel}`);
        }
        function stopAlarm() {
            sendCmd('/alarm?stop=1');
        }
        function setPomo(min) {
            sendCmd(`/pomo?min=${min}`);
        }
        function setDday(on) {
            const title = encodeURIComponent(document.getElementById('ddayTitle').value);
            const date = document.getElementById('ddayDate').value;
            sendCmd(`/dday?on=${on}&title=${title}&date=${date}`);
        }
        function toggleNight() {
            const next = state.nightOffEnabled ? 0 : 1;
            const ns = document.getElementById('nightStart').value;
            const ne = document.getElementById('nightEnd').value;
            sendCmd(`/dday?night=${next}&ns=${ns}&ne=${ne}`);
        }
        function toggle24H() {
            sendCmd(`/settings?h24=${state.use24H ? 0 : 1}`);
        }
        function toggleChime() {
            sendCmd(`/settings?chime=${state.chimeEnabled ? 0 : 1}`);
        }
        function toggleTempAlert() {
            const limit = document.getElementById('tempLimit').value;
            sendCmd(`/settings?talert=${state.tempAlertEnabled ? 0 : 1}&tlimit=${limit}`);
        }
        function setLcdMode(m) {
            sendCmd(`/lcd?mode=${m}`);
        }
        function sendCustomText() {
            const l1 = encodeURIComponent(document.getElementById('line1').value);
            const l2 = encodeURIComponent(document.getElementById('line2').value);
            sendCmd(`/lcd?mode=2&l1=${l1}&l2=${l2}`);
        }

        window.addEventListener('DOMContentLoaded', () => {
            if (window.location.protocol.startsWith('http')) {
                document.getElementById('ipInput').value = window.location.host;
                connectBoard();
            }
        });
    </script>
</body>

</html>
)rawliteral";

void sendCors() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "*");
}

void stopBuzzer() {
  noTone(BUZZER_PIN);
  analogWrite(BUZZER_PIN, 0);
  digitalWrite(BUZZER_PIN, LOW);
}

void softBeep(int freq = 1000, int durationMs = 60) {
  analogWriteFreq(freq);
  analogWrite(BUZZER_PIN, BUZZER_VOL);
  delay(durationMs);
  stopBuzzer();
}

void playMelody(int type) {
  if (type == 0) {
    for (int i = 0; i < 2; i++) {
      softBeep(1000, 50);
      delay(80);
    }
  } else if (type == 1) {
    int notes[] = {523, 659, 784, 1047};
    for (int i = 0; i < 4; i++) {
      analogWriteFreq(notes[i]);
      analogWrite(BUZZER_PIN, BUZZER_VOL);
      delay(100);
    }
    stopBuzzer();
  } else {
    int notes[] = {784, 659, 784, 988, 1047};
    for (int i = 0; i < 5; i++) {
      analogWriteFreq(notes[i]);
      analogWrite(BUZZER_PIN, BUZZER_VOL);
      delay(100);
    }
    stopBuzzer();
  }
}

void readSensor() {
  float h = dht.readHumidity(true);
  float t = dht.readTemperature();
  if (!isnan(t) && !isnan(h)) {
    curTemp = t;
    curHumi = h;
    sensorValid = true;
    Serial.printf("DHT OK: T=%.1fC H=%.1f%%\n", curTemp, curHumi);
  } else {
    Serial.println("DHT read failed (NaN)");
  }
}

void fetchExternalWeather() {
  if (WiFi.status() != WL_CONNECTED)
    return;
  WiFiClient client;
  HTTPClient http;
  http.setTimeout(3000);
  if (http.begin(client, "http://wttr.in/Seoul?format=%C+%t")) {
    int code = http.GET();
    if (code == 200) {
      String payload = http.getString();
      payload.trim();
      payload.replace("°", "");
      if (payload.length() > 0 && payload.length() < 20) {
        extWeather = payload;
      }
    }
    http.end();
  }
}

int calcDday(struct tm *t) {
  int y = ddayDate.substring(0, 4).toInt();
  int m = ddayDate.substring(5, 7).toInt();
  int d = ddayDate.substring(8, 10).toInt();
  struct tm target = {0};
  target.tm_year = y - 1900;
  target.tm_mon = m - 1;
  target.tm_mday = d;
  time_t nowSec = mktime(t);
  time_t tgtSec = mktime(&target);
  return (int)ceil(difftime(tgtSec, nowSec) / 86400.0);
}

void setupRoutes() {
  server.onNotFound([]() {
    sendCors();
    if (server.method() == HTTP_OPTIONS)
      server.send(204);
    else
      server.send(404, "text/plain", "Not Found");
  });

  server.on("/", []() {
    server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
  });

  server.on("/status", []() {
    sendCors();
    time_t now = time(nullptr);
    struct tm *t = localtime(&now);
    char dateBuf[16], timeBuf[16];
    strftime(dateBuf, sizeof(dateBuf), "%Y-%m-%d", t);
    strftime(timeBuf, sizeof(timeBuf), "%H:%M:%S", t);

    long pomoRemain = 0;
    if (pomoRunning) {
      if (millis() < pomoEndMillis)
        pomoRemain = (pomoEndMillis - millis()) / 1000;
      else {
        pomoRunning = false;
        playMelody(1);
      }
    }

    String json = "{";
    json += "\"date\":\"" + String(dateBuf) + "\",";
    json += "\"time\":\"" + String(timeBuf) + "\",";
    json += "\"temp\":" + String(curTemp, 1) + ",";
    json += "\"humi\":" + String(curHumi, 0) + ",";
    json += "\"weather\":\"" + extWeather + "\",";
    json += "\"alarmEnabled\":" + String(alarmEnabled ? "true" : "false") + ",";
    json += "\"alarmRinging\":" + String(alarmRinging ? "true" : "false") + ",";
    json += "\"pomoRunning\":" + String(pomoRunning ? "true" : "false") + ",";
    json += "\"pomoRemain\":" + String(pomoRemain) + ",";
    json += "\"ddayEnabled\":" + String(ddayEnabled ? "true" : "false") + ",";
    json += "\"ddayDays\":" + String(calcDday(t)) + ",";
    json += "\"use24H\":" + String(use24H ? "true" : "false") + ",";
    json += "\"chimeEnabled\":" + String(chimeEnabled ? "true" : "false") + ",";
    json +=
        "\"tempAlertEnabled\":" + String(tempAlertEnabled ? "true" : "false") +
        ",";
    json += "\"nightOffEnabled\":" + String(nightOffEnabled ? "true" : "false");
    json += "}";
    server.send(200, "application/json", json);
  });

  server.on("/alarm", []() {
    sendCors();
    if (server.hasArg("on"))
      alarmEnabled = (server.arg("on") == "1");
    if (server.hasArg("h"))
      alarmHour = server.arg("h").toInt();
    if (server.hasArg("m"))
      alarmMin = server.arg("m").toInt();
    if (server.hasArg("melody"))
      alarmMelody = server.arg("melody").toInt();
    if (server.hasArg("preview"))
      playMelody(server.arg("melody").toInt());
    if (server.hasArg("stop")) {
      alarmRinging = false;
      stopBuzzer();
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/pomo", []() {
    sendCors();
    if (server.hasArg("min")) {
      int m = server.arg("min").toInt();
      if (m > 0) {
        pomoRunning = true;
        pomoEndMillis = millis() + (unsigned long)m * 60000UL;
        pomoLabel = (m >= 20) ? "FOCUS" : "BREAK";
      } else {
        pomoRunning = false;
      }
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/dday", []() {
    sendCors();
    if (server.hasArg("on"))
      ddayEnabled = (server.arg("on") == "1");
    if (server.hasArg("title"))
      ddayTitle = server.arg("title");
    if (server.hasArg("date"))
      ddayDate = server.arg("date");
    if (server.hasArg("night"))
      nightOffEnabled = (server.arg("night") == "1");
    if (server.hasArg("ns"))
      nightStart = server.arg("ns").toInt();
    if (server.hasArg("ne"))
      nightEnd = server.arg("ne").toInt();
    server.send(200, "text/plain", "OK");
  });

  server.on("/settings", []() {
    sendCors();
    if (server.hasArg("h24"))
      use24H = (server.arg("h24") == "1");
    if (server.hasArg("chime"))
      chimeEnabled = (server.arg("chime") == "1");
    if (server.hasArg("talert")) {
      tempAlertEnabled = (server.arg("talert") == "1");
      tempAlertTriggered = false;
    }
    if (server.hasArg("tlimit"))
      tempLimit = server.arg("tlimit").toFloat();
    server.send(200, "text/plain", "OK");
  });

  server.on("/lcd", []() {
    sendCors();
    if (server.hasArg("mode")) {
      lcdMode = server.arg("mode").toInt();
      lcd.clear();
    }
    if (server.hasArg("l1"))
      customLine1 = server.arg("l1");
    if (server.hasArg("l2"))
      customLine2 = server.arg("l2");
    server.send(200, "text/plain", "OK");
  });

  server.on("/device", []() {
    sendCors();
    if (server.hasArg("bl")) {
      manualBacklight = !manualBacklight;
      if (manualBacklight)
        lcd.backlight();
      else
        lcd.noBacklight();
    }
    if (server.hasArg("weather"))
      fetchExternalWeather();
    server.send(200, "text/plain", "OK");
  });
}

void printPaddedLine(uint8_t row, const String &text) {
  char buf[17];
  snprintf(buf, sizeof(buf), "%-16s", text.substring(0, 16).c_str());
  lcd.setCursor(0, row);
  lcd.print(buf);
}

void updateLcdDisplay() {
  time_t now = time(nullptr);
  struct tm *t = localtime(&now);

  if (nightOffEnabled) {
    int h = t->tm_hour;
    bool isNight = (nightStart > nightEnd) ? (h >= nightStart || h < nightEnd)
                                           : (h >= nightStart && h < nightEnd);
    if (isNight)
      lcd.noBacklight();
    else if (manualBacklight)
      lcd.backlight();
  }

  if (pomoRunning) {
    long rem =
        (pomoEndMillis > millis()) ? (pomoEndMillis - millis()) / 1000 : 0;
    printPaddedLine(0, "POMODORO " + pomoLabel);
    char buf[17];
    sprintf(buf, "Left: %02ld:%02ld", rem / 60, rem % 60);
    printPaddedLine(1, buf);
    return;
  }

  if (lcdMode == 2) {
    printPaddedLine(0, customLine1);
    printPaddedLine(1, customLine2);
    return;
  }

  char line1[17];
  int dispHour = t->tm_hour;
  if (!use24H) {
    dispHour = dispHour % 12;
    if (dispHour == 0)
      dispHour = 12;
  }
  sprintf(line1, "%02d/%02d %02d:%02d:%02d", t->tm_mon + 1, t->tm_mday,
          dispHour, t->tm_min, t->tm_sec);
  printPaddedLine(0, line1);

  if (lcdMode == 1 && (t->tm_sec % 6 < 3)) {
    if (ddayEnabled) {
      int d = calcDday(t);
      String dStr =
          ddayTitle + (d >= 0 ? " D-" + String(d) : " D+" + String(-d));
      printPaddedLine(1, dStr);
    } else {
      printPaddedLine(1, extWeather);
    }
  } else {
    char line2[17];
    if (sensorValid) {
      sprintf(line2, "T:%.1fC  H:%.0f%%", curTemp, curHumi);
    } else {
      sprintf(line2, "T:--.-C H:--%%");
    }
    printPaddedLine(1, line2);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  analogWriteRange(255);
  stopBuzzer();
  softBeep(1000, 60);

  Wire.begin(D2, D1);
  dht.begin();
  lcd.init();
  lcd.backlight();

  WiFi.persistent(false);
  WiFi.disconnect(true);
  delay(200);
  WiFi.mode(WIFI_STA);
  lcd.setCursor(0, 0);
  lcd.print("WiFi Connecting ");
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 50) {
    delay(500);
    lcd.setCursor(retry % 16, 1);
    lcd.print(".");
    retry++;
  }

  lcd.clear();
  if (WiFi.status() == WL_CONNECTED) {
    String ip = WiFi.localIP().toString();
    Serial.println("\nBOARD_IP=" + ip);
    lcd.setCursor(0, 0);
    lcd.print("NodeMCU IP:");
    lcd.setCursor(0, 1);
    lcd.print(ip);
    configTime(9 * 3600, 0, "pool.ntp.org", "time.nist.gov");
    fetchExternalWeather();
    delay(4000);
  } else {
    Serial.println("\nWiFi Failed!");
    lcd.setCursor(0, 0);
    lcd.print("WiFi Failed!");
    delay(2000);
  }

  readSensor();
  if (!sensorValid) {
    delay(2100);
    readSensor();
  }
  lastSensorMillis = millis();

  setupRoutes();
  server.begin();
  lcd.clear();
  updateLcdDisplay();
}

void loop() {
  server.handleClient();

  unsigned long nowMs = millis();
  if (nowMs - lastSensorMillis >= 2500) {
    lastSensorMillis = nowMs;
    readSensor();

    if (sensorValid && tempAlertEnabled && curTemp >= tempLimit &&
        !tempAlertTriggered) {
      tempAlertTriggered = true;
      playMelody(0);
    }
  }

  if (nowMs - lastLcdMillis >= 1000) {
    lastLcdMillis = nowMs;
    updateLcdDisplay();

    time_t now = time(nullptr);
    struct tm *t = localtime(&now);

    if (chimeEnabled && now > 1600000000 && t->tm_min == 0 && t->tm_sec == 0 &&
        lastChimeHour != t->tm_hour) {
      lastChimeHour = t->tm_hour;
      softBeep(1000, 45);
    }

    if (alarmEnabled && now > 1600000000 && t->tm_hour == alarmHour &&
        t->tm_min == alarmMin && lastAlarmMin != t->tm_min) {
      lastAlarmMin = t->tm_min;
      alarmRinging = true;
      alarmStartMillis = nowMs;
    }
    if (alarmRinging) {
      if (nowMs - alarmStartMillis > 60000UL) {
        alarmRinging = false;
        stopBuzzer();
      } else {
        playMelody(alarmMelody);
      }
    }
  }

  if (nowMs - lastWeatherMillis >= 600000UL) {
    lastWeatherMillis = nowMs;
    fetchExternalWeather();
  }
}