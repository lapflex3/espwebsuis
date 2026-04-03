#include <WiFi.h>
#include <WebServer.h>
#include <FS.h>
#include <SPIFFS.h>
#include <ArduinoJson.h>

WebServer server(80);

#define RED_PIN   15
#define GREEN_PIN 16
#define BLUE_PIN  17
#define LAMP_PIN  18
#define FAN_PIN   19

String currentUser = "";
String currentRole = "";

// Semak user
bool checkUser(String user, String pass) {
  File file = SPIFFS.open("/users.json", "r");
  if (!file) return false;
  DynamicJsonDocument doc(2048);
  deserializeJson(doc, file);
  file.close();
  if (doc.containsKey(user) && doc[user]["password"] == pass) {
    currentRole = doc[user]["role"].as<String>();
    return true;
  }
  return false;
}

String getVLCStatus() {
  /HTTPClient http;
  http.begin("http://192.168.1.100:8080/requests/status.xml");
  http.setAuthorization("vlc", "vlcpass");
  int httpCode = http.GET();
  if (httpCode > 0) {
    String payload = http.getString();
    int start = payload.indexOf("<info name=\"title\">");
    int end = payload.indexOf("</info>", start);
    if (start != -1 && end != -1) {
      return payload.substring(start + 20, end);
    }
  }
  http.end();
  return "Tiada media dimainkan";
}

// Tambah user
void addUser(String user, String pass, String role="user") {
  File file = SPIFFS.open("/users.json", "r");
  DynamicJsonDocument doc(2048);
  if (file) {
    deserializeJson(doc, file);
    file.close();
  }
  JsonObject obj = doc.createNestedObject(user);
  obj["password"] = pass;
  obj["role"] = role;
  file = SPIFFS.open("/users.json", "w");
  serializeJson(doc, file);
  file.close();
}

// Page Suis ikut role
void handleSuis() {
  if (currentUser == "") {
    server.sendHeader("Location", "/login");
    server.send(303);
    return;

String nowPlaying = getVLCStatus();
html += "<p><b>Now Playing:</b> " + nowPlaying + "</p>";

  }
  String html = "<h1>Suis Kawalan</h1><div>";
  html += "<button onclick=\"location.href='/ledred'\">LED RED</button>";
  html += "<button onclick=\"location.href='/ledoff'\">LED OFF</button>";
  if (currentRole == "admin") {
    html += "<button onclick=\"location.href='/lamp'\">Lampu</button>";
    html += "<button onclick=\"location.href='/fan'\">Kipas</button>";
  }
  html += "<button onclick=\"location.href='http://nasadef.com.my'\">Nasadef</button>";
  html += "<button onclick=\"location.href='http://10.183.57.87'\">Local Folder</button>";
  html += "<button onclick=\"location.href='/logout'\">Logout</button>";
  html += "</div>";
  server.send(200, "text/html", html);
}

// Kawalan hardware
void handleLamp() { digitalWrite(LAMP_PIN, !digitalRead(LAMP_PIN)); server.sendHeader("Location", "/suis"); server.send(303); }
void handleFan()  { digitalWrite(FAN_PIN, !digitalRead(FAN_PIN)); server.sendHeader("Location", "/suis"); server.send(303); }
void handleLogout() { currentUser=""; currentRole=""; server.sendHeader("Location","/login"); server.send(303); }

void setup() {
  Serial.begin(115200);
  SPIFFS.begin(true);

  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  pinMode(LAMP_PIN, OUTPUT);
  pinMode(FAN_PIN, OUTPUT);

  // WiFi Extender
  WiFi.mode(WIFI_AP_STA);
  WiFi.begin("AiExt", "00000000"); // upstream
  WiFi.softAP("AIsuis", "00000000"); // repeater

  // Routes
  server.on("/login", HTTP_GET, [](){
    String html = "<h1>Login</h1><form method='POST'>User:<input name='user'><br>Password:<input type='password' name='pass'><br><input type='submit' value='Login'></form><p><a href='/signup'>Signup</a></p>";
    server.send(200, "text/html", html);
  });
  server.on("/login", HTTP_POST, [](){
    if (checkUser(server.arg("user"), server.arg("pass"))) {
      currentUser = server.arg("user");
      server.sendHeader("Location", "/suis");
      server.send(303);
    } else {
      server.send(200, "text/html", "<p>Login gagal</p><a href='/login'>Cuba lagi</a>");
    }
  });
  server.on("/signup", HTTP_GET, [](){
    String html = "<h1>Signup</h1><form method='POST'>User:<input name='user'><br>Password:<input type='password' name='pass'><br><input type='submit' value='Signup'></form>";
    server.send(200, "text/html", html);
  });
  server.on("/signup", HTTP_POST, [](){
    addUser(server.arg("user"), server.arg("pass"));
    server.sendHeader("Location", "/login");
    server.send(303);
  });
  server.on("/suis", handleSuis);
  server.on("/lamp", handleLamp);
  server.on("/fan", handleFan);
  server.on("/logout", handleLogout);

  server.begin();
}

void loop() {
  server.handleClient();
}
