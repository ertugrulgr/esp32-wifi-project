#include <WiFi.h>
#include <HTTPClient.h>

#define MAX_NETWORKS 20
#define RSSI_THRESHOLD 25
#define NETWORK_INCREASE 2

// WiFi bilgileri
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";


// PC'deki Flask server
const char* serverUrl = "http://192.168.1.100:5000/log";

String knownSSIDs[MAX_NETWORKS];
int knownRSSI[MAX_NETWORKS];
bool knownOpen[MAX_NETWORKS];
int knownCount = 0;

int baselineNetworkCount = 0;
int baselineOpenCount = 0;

void sendLog(String type, String message) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverUrl);
    http.addHeader("Content-Type", "application/json");

    String json = "{";
    json += "\"type\":\"" + type + "\",";
    json += "\"message\":\"" + message + "\"";
    json += "}";

    http.POST(json);
    http.end();
  }
}

int findNetwork(String ssid) {
  for (int i = 0; i < knownCount; i++) {
    if (knownSSIDs[i] == ssid) return i;
  }
  return -1;
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  Serial.print("WiFi baglaniyor");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi baglandi!");
  Serial.println(WiFi.localIP());

  Serial.println(" Ortam profili olusturuluyor...");
  int n = WiFi.scanNetworks();

  baselineNetworkCount = n;

  for (int i = 0; i < n && i < MAX_NETWORKS; i++) {
    knownSSIDs[knownCount] = WiFi.SSID(i);
    knownRSSI[knownCount] = WiFi.RSSI(i);
    knownOpen[knownCount] = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);

    if (knownOpen[knownCount]) baselineOpenCount++;
    knownCount++;
  }

  sendLog("SYSTEM", "Ortam profili kaydedildi");
}

void loop() {
  int n = WiFi.scanNetworks();
  int currentOpenCount = 0;

  if (n >= baselineNetworkCount + NETWORK_INCREASE) {
    sendLog("DENSITY", "Ortam yogunlugu artti: " + String(n));
  }

  for (int i = 0; i < n; i++) {
    String ssid = WiFi.SSID(i);
    int rssi = WiFi.RSSI(i);
    bool open = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);

    if (open) currentOpenCount++;

    int index = findNetwork(ssid);

    if (index == -1) {
      sendLog("NEW_WIFI", "Yeni WiFi algilandi: " + ssid);
      if (knownCount < MAX_NETWORKS) {
        knownSSIDs[knownCount] = ssid;
        knownRSSI[knownCount] = rssi;
        knownOpen[knownCount] = open;
        knownCount++;
      }
    } else {
      int diff = abs(knownRSSI[index] - rssi);
      if (diff >= RSSI_THRESHOLD) {
        sendLog("RSSI_ANOMALY", "Sinyal degisti: " + ssid);
        knownRSSI[index] = rssi;
      }
    }
  }

  if (currentOpenCount > baselineOpenCount) {
    sendLog("OPEN_WIFI", "Acik WiFi sayisi artti");
    baselineOpenCount = currentOpenCount;
  }

  delay(5000);
}
