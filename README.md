# ESP8266 IoT 스마트 시계 및 웹 대시보드

NodeMCU v3(ESP8266)와 16x2 I2C LCD, DHT11 온습도 센서, 부저(Buzzer)를 이용해 제작한 **IoT 스마트 시계 및 웹 제어 대시보드**입니다.  
강의실 Wi-Fi(`403CLASS`) 환경에서 NTP 서버와 동기화하여 실시간 날짜·시각과 실내 온·습도를 LCD에 표시하며, 동일 네트워크의 웹 브라우저에서 알람, 뽀모도로 타이머, 디데이(D-Day)를 원격으로 설정할 수 있습니다.

---

## 1. 제출자 정보
* **학번:** 2026000680
* **제출일:** 2026년 12월 14일
* **GitHub 저장소:** https://github.com/2026000680-cmyk/iot-smart-clock

---

## 2. 시연 영상 (YouTube)
* **시연 영상 바로 보기:** https://youtu.be/7E0TmOYKfIg

---

## 3. 저장소 파일 구성
1. **`main.cpp`**: NodeMCU v3(ESP8266) 메인 펌웨어 및 내장 웹 대시보드 서버 소스코드 (`403CLASS` Wi-Fi 설정 적용)
2. **`platformio.ini`**: PlatformIO 보드(`nodemcuv2`) 및 라이브러리(`LiquidCrystal_I2C`, `DHT sensor library`) 환경 설정 파일
3. **`README.md`**: 프로젝트 개요 및 시연 영상 안내 문서
4. **`2026000680.md`**: 하드웨어 설계, 핀맵, 기능 구현 및 테스트 결과를 정리한 프로젝트 보고서

---

## 4. 하드웨어 핀 연결 (Pinmap)

| 부품명 | 모듈 핀 | NodeMCU v3 핀 | 비고 |
| :--- | :---: | :---: | :--- |
| **I2C 16x2 LCD** | SDA / SCL | D2 (GPIO4) / D1 (GPIO5) | I2C 주소 `0x27` |
| **I2C 16x2 LCD** | VCC / GND | VIN (5V) / GND | 백라이트 전원 |
| **DHT11 센서** | DATA | D5 (GPIO14) | 실시간 온도·습도 측정 |
| **DHT11 센서** | VCC / GND | 3V3 / GND | 센서 전원 |
| **수동/능동 부저** | (+) / (-) | D6 (GPIO12) / GND | 알람 및 타이머 종료 알림음 |

---

## 5. 웹 대시보드 접속 안내
1. NodeMCU 전원을 연결하면 `403CLASS` Wi-Fi에 자동 접속합니다.
2. 부팅 직후 LCD 화면에 출력되는 로컬 IP 주소를 확인합니다.
3. `403CLASS`에 연결된 PC 또는 스마트폰 브라우저에서 해당 IP 주소로 접속하면 대시보드 제어 화면이 열립니다.
