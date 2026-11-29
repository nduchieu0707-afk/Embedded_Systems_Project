// The Hardware ***
#include <WiFi.h>
#include <HTTPClient.h>
#include <DHT.h>

const char* ssid = "..."; // Your Wifi Name
const char* password = "..."; // Your Passwords Name
const String serverUrl = "http://...:3636"; // Your Computer Ip

const int PIN_SOIL = 26, PIN_TRAY = 27, PIN_DHT = 15;
const int PIN_PUMP = 14, PIN_BUZZER = 13; 

int currentProfile = 1; 
int gardenMode = 1;     

DHT dht(PIN_DHT, DHT22);
unsigned long lastSend = 0, lastConfigFetch = 0, lastRead = 0;

struct Profile { int soilMin; float tempMax; };
const Profile PROFILES[] = {
  {50, 24}, // LEAFY
  {40, 24}, // ROOT
  {60, 24}, // MUSHROOM
  {35, 29}  // FRUIT
};

// Ask the Node.js server which plant type and environment the user selected
void fetchConfig() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverUrl + "/api/config"); 
    int code = http.GET();
    
    if (code == 200) { 
      String payload = http.getString(); 
      
      int pIdx = payload.indexOf("\"profile\":");
      int mIdx = payload.indexOf("\"mode\":");
      
      // Bọc kiểm tra để chống crash mạch nếu Server trả rác
      if (pIdx != -1 && mIdx != -1) {
        // 1. Khai báo 2 biến MỚI ở đây (đây là chỗ bạn bị thiếu)
        int newProfile = payload.substring(pIdx + 10, pIdx + 11).toInt();
        int newMode = payload.substring(mIdx + 7, mIdx + 8).toInt(); 

        // 2. So sánh và in ra thông báo nếu có thay đổi
        if (newProfile != currentProfile) {
          currentProfile = newProfile;
          Serial.print("[WEB UPDATE] Changed to Crop Profile: ");
          Serial.println(currentProfile);
        }
        
        if (newMode != gardenMode) {
          gardenMode = newMode;
          Serial.print("[WEB UPDATE] Changed to Garden Mode: ");
          if (gardenMode == 1) Serial.println("INDOOR (Anti wetflood)");
          else Serial.println("OUTDOOR (Rain detection)");
        }
      }
    }
    // Close the HTTP connection to free up memory
    http.end();
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_PUMP, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_SOIL, INPUT);
  pinMode(PIN_TRAY, INPUT);
  analogReadResolution(12);
  dht.begin();
  digitalWrite(PIN_PUMP, LOW);
  noTone(PIN_BUZZER);

  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi Connected!");
}

void loop() {
  // 1. Fetch config every 5 seconds
  // Every 5 seconds, it calls the `fetchConfig() to check with the server whether the
  // user has changed the plant type or environmental mode.
  if (millis() - lastConfigFetch >= 5000) {
    lastConfigFetch = millis();
    fetchConfig();
  }

  // 2. Read sensors every 2 seconds
  if (millis() - lastRead >= 2000) {
    lastRead = millis();
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    int soilRaw = analogRead(PIN_SOIL);
    int waterRaw = analogRead(PIN_TRAY);
    
    if (isnan(t)) t = 0; 
    if (isnan(h)) h = 0;

    // --- AUTOMATIC CONTROL LOGIC ---
    bool isRaining = (waterRaw > 1500 && gardenMode == 2); 
    bool isFlooded = (waterRaw > 1500 && gardenMode == 1); 
    bool isDry = (soilRaw > 3000); 
    
    if (isFlooded) {
      digitalWrite(PIN_PUMP, LOW); 
      tone(PIN_BUZZER, 1500);      
    } else if (isRaining) {
      digitalWrite(PIN_PUMP, LOW); 
      noTone(PIN_BUZZER);          
    } else if (isDry) {
      digitalWrite(PIN_PUMP, HIGH); 
      noTone(PIN_BUZZER);
    } else {
      digitalWrite(PIN_PUMP, LOW);  
      noTone(PIN_BUZZER);
    }

    // 3. Send data to Server (Reduced to every 3 SECONDS for faster Web updates)
    if (millis() - lastSend >= 3000 && WiFi.status() == WL_CONNECTED) {
      lastSend = millis();
      HTTPClient http;
      http.begin(serverUrl + "/api/data");
      http.addHeader("Content-Type", "application/json");
      
      String json = "{\"soil\":" + String(soilRaw) + ",\"temp\":" + String(t,1) + 
                    ",\"hum\":" + String(h,1) + ",\"water\":" + String(waterRaw) + 
                    ",\"pump\":" + String(digitalRead(PIN_PUMP)) + "}";
      
      int httpCode = http.POST(json);
      
      // PRINT ERROR CODE FOR DEBUGGING
      if (httpCode > 0) {
        Serial.print("=> Data sent to Server! Code: ");
        Serial.println(httpCode);
      } else {
        Serial.print("=> DATA SEND ERROR! Code: ");
        Serial.println(httpCode); 
        // If code is -1: Firewall blocked, wrong IP, or Node.js Server is not running
      }
      http.end();
    }
  }
}
