#include <WiFi.h>
#include <WebServer.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include <DHT.h>
#include <time.h>

#include "SPIFFS.h"
#include "FS.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>
// =====================================================
// WIFI
// =====================================================
const char* ssid ="POCO M6 Plus 5G";
const char* password = "sri@1234";

// =====================================================
// NTP TIME
// =====================================================
const char* ntpServer = "pool.ntp.org";

const long gmtOffset_sec = 19800;

const int daylightOffset_sec = 0;

// =====================================================
// OLED
// =====================================================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// =====================================================
// DHT11
// =====================================================
#define DHTPIN 14
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// =====================================================
// MQ135
// =====================================================
#define MQ135_PIN 34
// pressure pin
#define PRESSURE_PIN 35

// =====================================================
// BUZZER
// =====================================================
#define BUZZER_PIN 27

// =====================================================
// WEB SERVER
// =====================================================
WebServer server(80);

// =====================================================
// VARIABLES
// =====================================================
float temperature = 0;
float humidity = 0;
int smokeValue = 0;
int pressureValue = 0;
float smokePPM = 0.0;
float pressurePa = 0.0;
bool fireDetected = false;
String historyData = "";
String rainfallPrediction = "Waiting...";
float rainfallProbability = 0.0;

// =====================================================
// 5 MINUTE STORAGE TIMER
// =====================================================
unsigned long lastSaveTime = 0;

// =====================================================
// HTML PAGE
// =====================================================
String getHTMLPage()
{
  String html = "<!DOCTYPE html><html>";

  html += "<head>";

  html += "<meta http-equiv='refresh' content='5'>";

  html += "<title>Rainfall Monitoring System</title>";

  html += "<style>";

  html += "body{";
  html += "font-family:Arial;";
  html += "background:#111;";
  html += "color:white;";
  html += "text-align:center;";
  html += "}";

  html += ".card{";
  html += "background:#222;";
  html += "padding:20px;";
  html += "margin:20px;";
  html += "border-radius:15px;";
  html += "}";

  html += "table{";
  html += "width:95%;";
  html += "border-collapse:collapse;";
  html += "margin:auto;";
  html += "}";

  html += "th,td{";
  html += "padding:8px;";
  html += "border:1px solid white;";
  html += "}";

  html += "th{";
  html += "background:#444;";
  html += "}";

  html += "button{";
  html += "padding:10px;";
  html += "font-size:18px;";
  html += "border-radius:10px;";
  html += "}";

  html += "</style>";

  html += "</head>";

  html += "<body>";

  html += "<h1>ESP32 WEATHER MONITORING SYSTEM</h1>";

  // =====================================================
  // LIVE DATA
  // =====================================================
  html += "<div class='card'>";

  html += "<h2>Temperature : " + String(temperature) + " C</h2>";

  html += "<h2>Humidity : " + String(humidity) + " %</h2>";

 html += "<h2>Smoke : " + String(smokePPM) + " ppm</h2>";

html += "<h2>Pressure : " + String(pressurePa) + " Pa</h2>";


 html += "<br>";

html += "<h2>Rainfall Prediction</h2>";

if (rainfallPrediction == "yes")
{
  html += "<h2 style='color:deepskyblue;'>🌧 RAINFALL EXPECTED</h2>";

  html += "<h3>Probability: " +
          String(rainfallProbability, 1) +
          " %</h3>";
}
else if (rainfallPrediction == "no")
{
  html += "<h2 style='color:lightgreen;'>☀ NO RAINFALL EXPECTED</h2>";

  html += "<h3>Probability: " +
          String(rainfallProbability, 1) +
          " %</h3>";
}
else
{
  html += "<h2>Prediction: " +
          rainfallPrediction +
          "</h2>";
}

html += "<br>";

html += "<a href='/download'>";

html += "<button>Download CSV</button>";

html += "</a>";

  html += "</div>";

  // =====================================================
  // HISTORY TABLE
  // =====================================================
  html += "<div class='card'>";

  html += "<h2>Previous Data (5 Minute Interval)</h2>";

  html += "<table>";

  html += "<tr>";

  html += "<th>Date</th>";

  html += "<th>Time</th>";

  html += "<th>Temperature</th>";

  html += "<th>Humidity</th>";
html += "<th>Pressure</th>";
  html += "<th>Smoke</th>";
  

  html += "</tr>";

  html += historyData;

  html += "</table>";

  html += "</div>";

  html += "</body>";

  html += "</html>";

  return html;
}

// =====================================================
// ROOT PAGE
// =====================================================
void handleRoot()
{
  server.send(200, "text/html", getHTMLPage());
}

// =====================================================
// DOWNLOAD CSV
// =====================================================
void handleDownload()
{
  File file = SPIFFS.open("/data.csv");

  server.streamFile(file, "text/csv");

  file.close();
}
void getRainfallPrediction()
{
    if (WiFi.status() != WL_CONNECTED)
    {
        rainfallPrediction = "WiFi Disconnected";
        rainfallProbability = 0;

        Serial.println("WiFi disconnected!");

        return;
    }

    HTTPClient http;

    String serverURL = "http://10.134.180.46:5000/predict";
       
    Serial.println();
    Serial.println("================================");
    Serial.println("Connecting to AI server:");
    Serial.println(serverURL);

    http.begin(serverURL);

    http.addHeader(
        "Content-Type",
        "application/json"
    );

    String jsonData = "{";

    jsonData += "\"pressure\":";
    jsonData += String(pressurePa / 100.0, 2);

    jsonData += ",";

    jsonData += "\"temperature\":";
    jsonData += String(temperature, 2);

    jsonData += ",";

    jsonData += "\"humidity\":";
    jsonData += String(humidity, 2);

    jsonData += "}";


    Serial.println("Sending data to AI server:");
    Serial.println(jsonData);


    int httpResponseCode =
        http.POST(jsonData);


    Serial.print("HTTP Response Code: ");
    Serial.println(httpResponseCode);


    if (httpResponseCode > 0)
    {
        String response =
            http.getString();

        Serial.println("AI Response:");
        Serial.println(response);


        if (httpResponseCode == 200)
        {
            DynamicJsonDocument doc(2048);

            DeserializationError error =
                deserializeJson(doc, response);


            if (!error)
            {
                rainfallPrediction =
                    doc["prediction"]
                       ["rainfall_expected"]
                       .as<String>();


                // Your Flask response contains probability
                rainfallProbability =
                    doc["prediction"]
                       ["probability"]
                       .as<float>() * 100.0;


                Serial.print(
                    "Rainfall Prediction: "
                );

                Serial.println(
                    rainfallPrediction
                );


                Serial.print(
                    "Probability: "
                );

                Serial.print(
                    rainfallProbability
                );

                Serial.println("%");
            }
            else
            {
                Serial.println(
                    "JSON parsing failed!"
                );

                rainfallPrediction =
                    "AI Error";

                rainfallProbability = 0;
            }
        }
    }
    else
    {
        rainfallPrediction =
            "Server Error";

        rainfallProbability = 0;

        Serial.print(
            "HTTP Error: "
        );

        Serial.println(
            httpResponseCode
        );

        Serial.println(
            "Could not connect to Flask server."
        );
    }


    http.end();

    Serial.println(
        "================================"
    );
}
// =====================================================
// SETUP
// =====================================================
void handleAPIData()
{
    String json = "{";

    json += "\"temperature\":";
    json += String(temperature, 2);
    json += ",";

    json += "\"humidity\":";
    json += String(humidity, 2);
    json += ",";

    json += "\"pressure_hPa\":";
    json += String(pressurePa / 100.0, 2);
    json += ",";

    json += "\"smoke_ppm\":";
    json += String(smokePPM, 2);
    json += ",";

    json += "\"rainfall_prediction\":\"";
    json += rainfallPrediction;
    json += "\",";

    json += "\"rainfall_probability\":";
    json += String(rainfallProbability, 2);

    json += "}";


    // Allow the new website to access ESP32
    server.sendHeader(
        "Access-Control-Allow-Origin",
        "*"
    );


    server.send(
        200,
        "application/json",
        json
    );
}




void setup()
{
  Serial.begin(115200);

  delay(1000);

  Serial.println("ESP32 WEATHER MONITORING SYSTEM");

  // =====================================================
  // DHT11
  // =====================================================
  dht.begin();

  // =====================================================
  // BUZZER
  // =====================================================
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(BUZZER_PIN, LOW);

  // =====================================================
  // OLED
  // =====================================================
  Wire.begin(21, 22);

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
  {
    Serial.println("OLED FAILED");

    while(1);
  }

  display.clearDisplay();

  display.setTextSize(1);

  display.setTextColor(WHITE);

  display.setCursor(0,0);

  display.println("Starting System");

  display.display();

  delay(2000);

  // =====================================================
  // SPIFFS
  // =====================================================
  if(!SPIFFS.begin(true))
  {
    Serial.println("SPIFFS Failed");

    return;
  }

  Serial.println("SPIFFS READY");
// =====================================================
// SPIFFS
// =====================================================
if(!SPIFFS.begin(true))
{
  Serial.println("SPIFFS Failed");
  return;
}

Serial.println("SPIFFS READY");

if(!SPIFFS.exists("/data.csv"))
{
    File file = SPIFFS.open("/data.csv", FILE_WRITE);

    if(file)
    {
        file.println("Date,Time,Temperature,Humidity,Pressure,Smoke");
        file.close();

        Serial.println("New CSV created.");
    }
}
else
{
    Serial.println("Old CSV found. Keeping previous data.");
}
  // =====================================================
  // WIFI
  // =====================================================
  WiFi.mode(WIFI_STA);

  display.clearDisplay();

  display.setCursor(0,0);

  display.println("Connecting WiFi");

  display.display();

  Serial.println("Connecting WiFi...");

  WiFi.begin(ssid, password);

  while(WiFi.status() != WL_CONNECTED)
  {
    delay(500);

    Serial.print(".");
  }

  Serial.println();

  Serial.println("WIFI CONNECTED");

  Serial.print("IP Address : ");

  Serial.println(WiFi.localIP());

  // =====================================================
  // INTERNET TIME
  // =====================================================
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  Serial.println("Time Configured");

  // =====================================================
  // OLED
  // =====================================================
  display.clearDisplay();

  display.setCursor(0,0);

  display.println("WiFi Connected");

  display.println("");

  display.print("IP:");

  display.println(WiFi.localIP());

  display.display();

  delay(5000);

  // =====================================================
  // WEB SERVER
  // =====================================================
  server.on("/", handleRoot);

  server.on("/download", handleDownload);
  server.on("/api/data", handleAPIData);
  
  server.begin();

  Serial.println("WEB SERVER STARTED");
}

// =====================================================
// LOOP
// =====================================================
void loop()
{
  server.handleClient();

  // =====================================================
  // SENSOR READINGS
  // =====================================================
  temperature = dht.readTemperature();

  humidity = dht.readHumidity();

  smokeValue = analogRead(MQ135_PIN);
pressureValue = analogRead(PRESSURE_PIN);

 smokePPM = (smokeValue/4095.0)*1000.0;

 pressurePa = 90000 + (pressureValue/4095.0)*20000;
getRainfallPrediction();
  // =====================================================
  // FIRE DETECTION
  // =====================================================
  fireDetected = false;

  if(temperature > 45 || smokeValue > 2000)
  {
    fireDetected = true;
  }

  // =====================================================
  // BUZZER
  // =====================================================
  if(fireDetected)
  {
    digitalWrite(BUZZER_PIN, HIGH);
  }
  else
  {
    digitalWrite(BUZZER_PIN, LOW);
  }

  // =====================================================
  // OLED DISPLAY
  // =====================================================
  display.clearDisplay();

  display.setCursor(0,0);

  display.print("Temp:");
  display.print(temperature);

  display.println(" C");

  display.print("Hum:");
  display.print(humidity);

  display.println(" %");

 display.print("Smoke:");
display.print(smokePPM);
display.println(" ppm");

display.print("Pres:");
display.print(pressurePa);
display.println(" Pa");
  if(fireDetected)
  {
    display.println("ALERT!");
  }
  else
  {
    display.println("SAFE");
  }

  display.display();

  // =====================================================
  // SAVE DATA EVERY 5 MINUTES
  // =====================================================
  if(millis() - lastSaveTime >= 300000 || lastSaveTime == 0)
  {
    lastSaveTime = millis();

    struct tm timeinfo;

    String currentDate = "N/A";

    String currentTime = "N/A";

    if(getLocalTime(&timeinfo))
    {
      char dateBuffer[20];

      strftime(dateBuffer, sizeof(dateBuffer), "%d-%m-%Y", &timeinfo);

      char timeBuffer[20];

      strftime(timeBuffer, sizeof(timeBuffer), "%H:%M:%S", &timeinfo);

      currentDate = String(dateBuffer);

      currentTime = String(timeBuffer);
    }

    // =====================================================
    // STORE HISTORY TABLE
    // =====================================================
    String newEntry = "";

    newEntry += "<tr>";

    newEntry += "<td>" + currentDate + "</td>";

    newEntry += "<td>" + currentTime + "</td>";

    newEntry += "<td>" + String(temperature) + " C</td>";

    newEntry += "<td>" + String(humidity) + " %</td>";
   newEntry += "<td>" + String(pressurePa) + " Pa</td>";

newEntry += "<td>" + String(smokePPM) + " ppm</td>";

    newEntry += "</tr>";

    historyData = newEntry + historyData;

    // =====================================================
    // LIMIT MEMORY
    // =====================================================
    if(historyData.length() > 12000)
    {
      historyData = historyData.substring(0, 12000);
    }

    // =====================================================
    // SAVE CSV
    // =====================================================
    File file = SPIFFS.open("/data.csv", FILE_APPEND);

    if(file)
    {
      file.print(currentDate);

      file.print(",");

      file.print(currentTime);

      file.print(",");

      file.print(temperature);

      file.print(",");

      file.print(humidity);

      file.print(",");
     file.print(pressurePa);

file.print(",");

file.println(smokePPM);

      file.close();

      Serial.println("DATA SAVED TO CSV");
    }
    else
    {
      Serial.println("CSV FILE ERROR");
    }

    // =====================================================
    // SERIAL MONITOR
    // =====================================================
    Serial.println();

    Serial.println("====== SAVED SENSOR DATA ======");

    Serial.print("Date : ");
    Serial.println(currentDate);

    Serial.print("Time : ");
    Serial.println(currentTime);

    Serial.print("Temperature : ");
    Serial.println(temperature);

    Serial.print("Humidity : ");
    Serial.println(humidity);

    Serial.print("Smoke : ");
Serial.print(smokePPM);
Serial.println(" ppm");

Serial.print("Pressure : ");
Serial.print(pressurePa);
Serial.println(" Pa");
    Serial.println("===============================");
  }

  delay(2000);
}