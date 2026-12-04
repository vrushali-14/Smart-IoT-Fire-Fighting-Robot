
#define ENABLE_USER_AUTH
#define ENABLE_DATABASE

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <FirebaseClient.h>
#include <TinyGPSPlus.h>
#include <ESP32Servo.h>

#define WIFI_SSID "OPPO F27 5G"
#define WIFI_PASSWORD "Vrushali@1403"

#define API_KEY "AIzaSyAEXGnTjblB4gsLR-AJZMekQwvec7xRSEg"
#define USER_EMAIL "vrusha14mhaismale@gmail.com"
#define USER_PASSWORD "Vrushali@2004"

#define DATABASE_URL "https://smart-fire-robot-ba48b-default-rtdb.asia-southeast1.firebasedatabase.app/"

void processData(AsyncResult &aResult);

UserAuth user_auth(API_KEY, USER_EMAIL, USER_PASSWORD);

FirebaseApp app;
WiFiClientSecure ssl_client;

using AsyncClient = AsyncClientClass;
AsyncClient async_client(ssl_client);

RealtimeDatabase Database;
TinyGPSPlus gps;
HardwareSerial gpsSerial(2);
Servo nozzleServo;

#define FLAME_LEFT 25
#define FLAME_CENTER 26
#define FLAME_RIGHT 27

#define MQ2_AO 34

#define ULTRASONIC_TRIG 32
#define ULTRASONIC_ECHO 33

#define ENA 23
#define IN1 18
#define IN2 19

#define ENB 13
#define IN3 21
#define IN4 22

#define RELAY_PIN 4

#define SERVO_PIN 14

bool dataSent = false;
unsigned long lastMissionRead = 0;
unsigned long lastFlameUpdate = 0;
unsigned long lastMQ2Update = 0;
unsigned long lastDistanceUpdate = 0;

bool emergencyStopActive = false;
bool missionStarted = false;
bool pumpState = false;
int currentSpeed = 0;
unsigned long lastTurnTime = 0;
bool obstacleTurnRight = true;

double targetLat = 0.0;
double targetLon = 0.0;
bool targetLocationAvailable = false;
bool obstacleDetected = false;
bool distanceSensorReady = false;
String activeRequestId = "";
bool missionCompleted = false;
bool targetReached = false;
unsigned long noFireStartTime = 0;
bool noFireTiming = false;
bool fireExtinguished = false;
bool fireSeenAtTarget = false;
bool connectionSafetyLockout = false;
unsigned long lastWiFiReconnect = 0;

void pumpOFF();

void setup() {
  Serial.begin(115200);
  nozzleServo.setPeriodHertz(50);
  nozzleServo.attach(SERVO_PIN, 500, 2400);
  nozzleServo.write(90);

  Serial.println("Servo Motor Initialized");
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17);
  Serial.println("GPS Software Initialized");
  
  pinMode(FLAME_LEFT, INPUT_PULLUP);
  pinMode(FLAME_CENTER, INPUT_PULLUP);
  pinMode(FLAME_RIGHT, INPUT_PULLUP);
  Serial.println("Flame Sensors Initialized");

  pinMode(ULTRASONIC_TRIG, OUTPUT);
  pinMode(ULTRASONIC_ECHO, INPUT);
  Serial.println("Ultrasonic Sensor Initialized");

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  Serial.println("Motor Driver Initialized");

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);
  Serial.println("Water Pump Relay Initialized");

  ledcAttach(ENA, 1000, 8);
  ledcAttach(ENB, 1000, 8);

  delay(1000);

  Serial.println("SMART FIRE FIGHTING ROBOT");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to Wi-Fi");

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }

  Serial.println("\nWi-Fi Connected!");
  Serial.println(WiFi.localIP());

  ssl_client.setInsecure();
  ssl_client.setConnectionTimeout(1000);
  ssl_client.setHandshakeTimeout(5);

  initializeApp(async_client, app, getAuth(user_auth),
                processData, "authTask");

  app.getApp<RealtimeDatabase>(Database);
  Database.url(DATABASE_URL);

  Serial.println("Firebase authentication started...");
}

void loop() {

  while (gpsSerial.available()) {
  char c = gpsSerial.read();
  Serial.write(c);
  gps.encode(c);
}

  app.loop();
  // WiFi Disconnection Safety
if (WiFi.status() != WL_CONNECTED) {

  stopMotors();
  pumpOFF();

  missionStarted = false;
  emergencyStopActive = true;
  connectionSafetyLockout = true;
  dataSent = false;

  if (millis() - lastWiFiReconnect >= 5000) {
    lastWiFiReconnect = millis();
    WiFi.reconnect();
  }

  return;
}

  if (app.ready()) {

    if (!dataSent) {
      dataSent = true;

      Serial.println("Firebase Connected!");

      Database.set<String>(
        async_client, "/robot/status",
        "ONLINE", processData, "robotStatus"
      );

      Database.set<String>(
        async_client, "/robot/missionStatus",
        "IDLE", processData, "missionStatus"
      );
    }

    // GPS Location Update
    if (gps.location.isUpdated() && gps.location.isValid()) {

      double latitude = gps.location.lat();
      double longitude = gps.location.lng();
      // Calculate Distance to Fire Location
if (targetLocationAvailable &&
    missionStarted && !emergencyStopActive) {

  double distanceToTarget = calculateGPSDistance(
    latitude, longitude, targetLat, targetLon
  );
  // Calculate Direction to Fire Location
double targetBearing = TinyGPSPlus::courseTo(
  latitude, longitude, targetLat, targetLon
);

Serial.print("Target Direction: ");
Serial.print(targetBearing, 2);
Serial.print(" degrees - ");
Serial.println(TinyGPSPlus::cardinal(targetBearing));

Database.set<double>(
  async_client,
  "/robot/targetBearing",
  targetBearing,
  processData,
  "targetBearing"
);

  Serial.print("Distance to Fire Location: ");
  Serial.print(distanceToTarget);
  Serial.println(" meters");

  Database.set<double>(
    async_client,
    "/robot/targetDistance",
    distanceToTarget,
    processData,
    "targetDistance"
  );
  // Target Reached
if (!targetReached && distanceToTarget <= 5.0) {

  targetReached = true;

  stopMotors();

  Serial.println("TARGET REACHED!");
  Serial.println("Robot Stopped at Fire Location.");
  Serial.println("Fire Detection Active.");
}
  if (targetReached) {
  stopMotors();
  Serial.println("Target Reached - Motors Stopped");
}
else if (obstacleDetected) {
  stopMotors();
  Serial.println("Obstacle Detected - GPS Control Paused");
}
else if (missionStarted && gps.course.isValid() && gps.speed.kmph() >= 1.0) {
  // Calculate Current Heading and Turning Direction
  double currentHeading = gps.course.deg();

  double turnDifference = targetBearing - currentHeading;

  if (turnDifference > 180) {
    turnDifference -= 360;
  }
  else if (turnDifference < -180) {
    turnDifference += 360;
  }

  Serial.print("Current Heading: ");
  Serial.println(currentHeading);

  Serial.print("Turning Difference: ");
  Serial.println(turnDifference);

 if (turnDifference > 15) {
  Serial.println("Direction: STEER RIGHT");
  steerRight(currentSpeed);
}
else if (turnDifference < -15) {
  Serial.println("Direction: STEER LEFT");
  steerLeft(currentSpeed);
}
else {
  Serial.println("Direction: FORWARD");
  moveForward(currentSpeed);
}

}
else if (missionStarted &&
         !emergencyStopActive &&
         !targetReached &&
         distanceSensorReady &&
         !obstacleDetected) {

  Serial.println("GPS Heading Unavailable - Starting Forward");
  moveForward(100);

}
else {
  stopMotors();
}

}  // Close targetLocationAvailable block

Database.set<double>(
  async_client, "/robot/latitude",
  latitude, processData, "gpsLatitude"
);

Database.set<double>(
  async_client, "/robot/longitude",
  longitude, processData, "gpsLongitude"
);

Serial.println("GPS Location Updated!");

}  // Close GPS Location Update block

    // Flame Sensor Update
    if (millis() - lastFlameUpdate >= 2000) {
      lastFlameUpdate = millis();

      int flameLeftValue = digitalRead(FLAME_LEFT);
      int flameCenterValue = digitalRead(FLAME_CENTER);
      int flameRightValue = digitalRead(FLAME_RIGHT);

      // Active LOW Flame Detection
      bool leftFire = (flameLeftValue == LOW);
      bool centerFire = (flameCenterValue == LOW);
      bool rightFire = (flameRightValue == LOW);

      // Fire Extinguishing Confirmation
bool anyFireDetected = leftFire || centerFire || rightFire;

if (targetReached && missionStarted && !emergencyStopActive) {

  if (anyFireDetected) {

    fireSeenAtTarget = true;
    noFireTiming = false;
    noFireStartTime = 0;
    fireExtinguished = false;

    Serial.println("Fire Detected - Extinguishing Active");

  }
  else if (fireSeenAtTarget) {

    if (!noFireTiming) {

      noFireTiming = true;
      noFireStartTime = millis();

      Serial.println("No Flame Detected - Confirmation Started");

    }
    else if (millis() - noFireStartTime >= 10000) {

      fireExtinguished = true;
      noFireTiming = false;

      Serial.println("FIRE EXTINGUISHED CONFIRMED!");
    }
  }
}
else {
  noFireTiming = false;
}

      // Automatic Nozzle Direction Control
      controlNozzleDirection(leftFire, centerFire, rightFire);

      // Final Mission Completion
if (targetReached &&
    fireExtinguished &&
    !missionCompleted &&
    !emergencyStopActive) {

  missionCompleted = true;
  missionStarted = false;

  stopMotors();
  pumpOFF();

  Database.set<bool>(
    async_client,
    "/mission/startCommand",
    false,
    processData,
    "missionAutoStop"
  );

  Database.set<String>(
    async_client,
    "/mission/missionStatus",
    "COMPLETED",
    processData,
    "missionCompleted"
  );

  Database.set<String>(
    async_client,
    "/robot/missionStatus",
    "COMPLETED",
    processData,
    "robotMissionCompleted"
  );

  if (activeRequestId.length() > 0) {

    String requestStatusPath = "/fireRequests/";
    requestStatusPath += activeRequestId;
    requestStatusPath += "/status";

    Database.set<String>(
      async_client,
      requestStatusPath,
      "COMPLETED",
      processData,
      "fireRequestCompleted"
    );
  }

  Serial.println("FIRE EXTINGUISHED!");
  Serial.println("MISSION COMPLETED!");
}

      Database.set<bool>(
      async_client,
      "/robot/pumpStatus",
      pumpState,
      processData,
      "pumpStatus"
      );

      Serial.print("Flame Left: ");
      Serial.println(flameLeftValue);

      Serial.print("Flame Center: ");
      Serial.println(flameCenterValue);

      Serial.print("Flame Right: ");
      Serial.println(flameRightValue);
      Serial.println("--------------------");

      Database.set<int>(
        async_client, "/robot/flameLeft",
        flameLeftValue, processData, "flameLeft"
      );

      Database.set<int>(
        async_client, "/robot/flameCenter",
        flameCenterValue, processData, "flameCenter"
      );

      Database.set<int>(
        async_client, "/robot/flameRight",
        flameRightValue, processData, "flameRight"
      );
    }

    // MQ2 Smoke Sensor Update
    if (millis() - lastMQ2Update >= 2000) {
      lastMQ2Update = millis();

      int smokeValue = analogRead(MQ2_AO);

      Database.set<int>(
        async_client, "/robot/smokeLevel",
        smokeValue, processData, "smokeLevel"
      );

      Serial.print("MQ2 Smoke Level: ");
      Serial.println(smokeValue);
    }

    // Ultrasonic Distance Update
    if (millis() - lastDistanceUpdate >= 2000) {
      lastDistanceUpdate = millis();

      float distance = getDistance();
      currentSpeed = calculateSpeed(distance);
      distanceSensorReady = (distance >= 0);
      if (missionStarted &&
    !emergencyStopActive &&
    !targetReached &&
    targetLocationAvailable) {

  if (distance < 0) {
    obstacleDetected = true;
    stopMotors();
    Serial.println("Distance unavailable - Robot Stopped");
  }
  else if (distance <= 20) {
    obstacleDetected = true;
    Serial.println("Obstacle Detected!");
    avoidObstacle();
  }
  else {
    obstacleDetected = false;
    Serial.println("Path Clear - GPS Navigation Allowed");
  }

}
else {
  obstacleDetected = false;
  stopMotors();
}
// GPS NOT AVAILABLE - ULTRASONIC BASED FALLBACK

if (missionStarted &&
    !emergencyStopActive &&
    !targetReached &&
    targetLocationAvailable &&
    !obstacleDetected &&
    distance > 20 &&
    !gps.location.isValid()) {

  Serial.println("GPS FIX NOT AVAILABLE - FORWARD MODE");

  moveForward(currentSpeed);
}
else if (missionStarted &&
         !gps.location.isValid() &&
         (distance <= 20)) {

  stopMotors();
  Serial.println("Obstacle/Invalid Distance - STOP");
}
      Serial.print("Obstacle Based Speed: ");
      Serial.println(currentSpeed);
      Database.set<int>(
      async_client,
      "/robot/currentSpeed",
      currentSpeed,
      processData,
      "currentSpeed"
      );

      if (distance >= 0) {
        Serial.print("Obstacle Distance: ");
        Serial.println(distance);
      } else {
        Serial.println("No Echo Received");
      }

      Database.set<float>(
        async_client, "/robot/distance",
        distance, processData, "distance"
      );
    }

    // Read Mission Data every 3 seconds
    if (millis() - lastMissionRead >= 3000) {
      lastMissionRead = millis();

      Serial.println("\nReading Mission Data...");

      Database.get(
        async_client,
        "/mission",
        processData,
        false,
        "missionRead"
      );
    }
  }
    else {
    stopMotors();
    pumpOFF();

    missionStarted = false;
    emergencyStopActive = true;
    connectionSafetyLockout = true;

    Serial.println("Firebase Not Ready - Robot STOPPED");
  }
}


bool getBoolValue(String json, String key) {
  String searchKey = "\"" + key + "\":";
  int pos = json.indexOf(searchKey);

  if (pos == -1) return false;

  pos += searchKey.length();

  while (pos < json.length() && json[pos] == ' ') {
    pos++;
  }

  return json.substring(pos, pos + 4) == "true";
}

int calculateSpeed(float distance) {

  if (distance > 50) {
    return 200;
  }
  else if (distance > 30) {
    return 140;
  }
  else if (distance > 20) {
    return 80;
  }
  else {
    return 0;
  }
}
void adjustMotorSpeed(int speed) {

  speed = constrain(speed, 0, 255);

  ledcWrite(ENA, speed);
  ledcWrite(ENB, speed);

  Serial.print("Motor Speed Updated: ");
  Serial.println(speed);
}

void moveForward(int speed) {

  if (emergencyStopActive) {
    stopMotors();
    return;
  }

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  ledcWrite(ENA, speed);
  ledcWrite(ENB, speed);
}

void moveBackward(int speed) {
  if (emergencyStopActive) {
  stopMotors();
  return;
}
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  ledcWrite(ENA, speed);
  ledcWrite(ENB, speed);
}

void turnLeft(int speed) {
  if (emergencyStopActive) {
  stopMotors();
  return;
}
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  ledcWrite(ENA, speed);
  ledcWrite(ENB, speed);
}

void avoidObstacle() {

  if (!missionStarted || emergencyStopActive) {
    stopMotors();
    return;
  }

  stopMotors();
  delay(300);

  if (!missionStarted || emergencyStopActive) {
    stopMotors();
    return;
  }

  moveBackward(100);
  delay(500);

  if (!missionStarted || emergencyStopActive) {
    stopMotors();
    return;
  }

  if (obstacleTurnRight) {
    turnRight(100);
    Serial.println("Turning Right");
  }
  else {
    turnLeft(100);
    Serial.println("Turning Left");
  }

  delay(600);
  stopMotors();

  obstacleTurnRight = !obstacleTurnRight;
}
void turnRight(int speed) {
  if (emergencyStopActive) {
  stopMotors();
  return;
}
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  ledcWrite(ENA, speed);
  ledcWrite(ENB, speed);
}
void steerRight(int speed) {
  if (emergencyStopActive) {
  stopMotors();
  return;
}

  speed = constrain(speed, 80, 200);

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  ledcWrite(ENA, speed);
  ledcWrite(ENB, speed * 0.65);
}

void steerLeft(int speed) {
  if (emergencyStopActive) {
  stopMotors();
  return;
}

  speed = constrain(speed, 80, 200);

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  ledcWrite(ENA, speed * 0.65);
  ledcWrite(ENB, speed);
}

void stopMotors() {
  ledcWrite(ENA, 0);
  ledcWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void pumpON() {
  if (emergencyStopActive) {
    digitalWrite(RELAY_PIN, HIGH);
    pumpState = false;
    return;
  }

  digitalWrite(RELAY_PIN, LOW);
  pumpState = true;
  Serial.println("Water Pump ON");
}

void pumpOFF() {
  digitalWrite(RELAY_PIN, HIGH);
  pumpState = false;
  Serial.println("Water Pump OFF");
}

void nozzleLeft() {
  nozzleServo.write(45);
  Serial.println("Nozzle Left");
}

void nozzleCenter() {
  nozzleServo.write(90);
  Serial.println("Nozzle Center");
}

void nozzleRight() {
  nozzleServo.write(135);
  Serial.println("Nozzle Right");
}

void controlNozzleDirection(bool leftFire, bool centerFire, bool rightFire) {
  // Automatic Water Pump Control

  int totalAngle = 0;
  int sensorCount = 0;

  if (leftFire) {
    totalAngle += 45;
    sensorCount++;
  }

  if (centerFire) {
    totalAngle += 90;
    sensorCount++;
  }

  if (rightFire) {
    totalAngle += 135;
    sensorCount++;
  }

  if (sensorCount > 0) {
    int targetAngle = totalAngle / sensorCount;
    nozzleServo.write(targetAngle);

    Serial.print("Nozzle Angle: ");
    Serial.println(targetAngle);
  } else {
  nozzleServo.write(90);
  Serial.println("No Fire Detected - Nozzle Center");
}
   // Flame Sensor Based Pump Control

  if (emergencyStopActive || !missionStarted) {
    pumpOFF();
  }
  else if (leftFire || centerFire || rightFire) {
    pumpON();
  }
  else {
    pumpOFF();
  }
}
float getDistance() {
  digitalWrite(ULTRASONIC_TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(ULTRASONIC_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(ULTRASONIC_TRIG, LOW);

  long duration = pulseIn(ULTRASONIC_ECHO, HIGH, 30000);

  if (duration == 0) {
    return -1;
  }

  float distance = duration * 0.0343 / 2;

  return distance;
}

void pumpON();
void pumpOFF();
bool getDoubleValue(String json, String key, double &value) {

  String searchKey = String("\"") + key + "\"";

  int keyIndex = json.indexOf(searchKey);

  if (keyIndex == -1) {
    return false;
  }

  int colonIndex = json.indexOf(':', keyIndex);

  if (colonIndex == -1) {
    return false;
  }

  int valueStart = colonIndex + 1;

  while (valueStart < json.length() &&
         json.charAt(valueStart) == ' ') {
    valueStart++;
  }

  int valueEnd = valueStart;

  while (valueEnd < json.length() &&
         json.charAt(valueEnd) != ',' &&
         json.charAt(valueEnd) != '}') {
    valueEnd++;
  }

  if (valueEnd == valueStart) {
    return false;
  }

  value = json.substring(valueStart, valueEnd).toDouble();

  return true;
}

double calculateGPSDistance(double lat1, double lon1,
                            double lat2, double lon2) {

  const double R = 6371000.0;

  double dLat = (lat2 - lat1) * 0.01745329252;
  double dLon = (lon2 - lon1) * 0.01745329252;

  double a = sin(dLat / 2) * sin(dLat / 2) +
             cos(lat1 * 0.01745329252) *
             cos(lat2 * 0.01745329252) *
             sin(dLon / 2) * sin(dLon / 2);

  if (a > 1.0) a = 1.0;

  double c = 2 * atan2(sqrt(a), sqrt(1.0 - a));

  return R * c;
}
void processMission(String json) {

  bool emergency = getBoolValue(json, "emergencyStop");
  bool start = getBoolValue(json, "startCommand");
  
  if (connectionSafetyLockout) {

  if (!start) {
    connectionSafetyLockout = false;
  }
  else {
    missionStarted = false;
    emergencyStopActive = true;

    stopMotors();
    pumpOFF();

    Serial.println("Safety Lockout Active - Waiting for STOP");
    return;
  }
}

 // Read Active Fire Request ID
int idKeyIndex = json.indexOf("\"activeRequestId\"");

if (idKeyIndex >= 0) {

  int colonIndex = json.indexOf(':', idKeyIndex);
  int openingQuote = json.indexOf('"', colonIndex + 1);
  int closingQuote = json.indexOf('"', openingQuote + 1);

  if (colonIndex >= 0 &&
      openingQuote >= 0 &&
      closingQuote > openingQuote) {

    String receivedRequestId = json.substring(
      openingQuote + 1, closingQuote
    );

    if (receivedRequestId.length() > 0 &&
        receivedRequestId != activeRequestId) {

      activeRequestId = receivedRequestId;
      missionCompleted = false;
      targetLocationAvailable = false;
      targetReached = false;
      fireSeenAtTarget = false;
      fireExtinguished = false;
      noFireTiming = false;
      noFireStartTime = 0;

      Serial.println("New Fire Request Received!");
      Serial.println(activeRequestId);
    }
  }
}

double receivedLat = 0.0;
double receivedLon = 0.0;

bool hasTargetLat = getDoubleValue(json, "targetLat", receivedLat);
bool hasTargetLon = getDoubleValue(json, "targetLon", receivedLon);

if (hasTargetLat && hasTargetLon) {
  targetLat = receivedLat;
  targetLon = receivedLon;
  targetLocationAvailable = true;

  Serial.print("Target Latitude: ");
  Serial.println(targetLat, 6);

  Serial.print("Target Longitude: ");
  Serial.println(targetLon, 6);
}

  Serial.println("\n--- COMMAND PROCESSING ---");

  if (emergency) {
    emergencyStopActive = true;
    missionStarted = false;
    stopMotors();
    pumpOFF();

    Serial.println("EMERGENCY STOP ACTIVATED!");
    Serial.println("Robot movement commands disabled.");
  }
  else if (start) {

  if (!targetLocationAvailable ||
      activeRequestId.length() == 0) {

    missionStarted = false;
    stopMotors();
    pumpOFF();

    Serial.println("Target Location Missing!");
  }
  else {

    bool newStart = !missionStarted;

    emergencyStopActive = false;
    missionStarted = true;

    if (newStart) {

      Database.set<String>(
        async_client,
        "/mission/missionStatus",
        "IN_PROGRESS",
        processData,
        "missionStarted"
      );

      Database.set<String>(
        async_client,
        "/robot/missionStatus",
        "IN_PROGRESS",
        processData,
        "robotMissionStarted"
      );
    }

    Serial.println("START COMMAND RECEIVED!");
    Serial.println("Mission Started.");
  }
}
  else {
    emergencyStopActive = false;
    missionStarted = false;

    stopMotors();
      pumpOFF();

  Serial.println("Robot is in IDLE state.");
  }
}

void processData(AsyncResult &aResult) {
  if (!aResult.isResult()) return;

  if (aResult.isEvent()) {
    Serial.println(aResult.eventLog().message());
  }

  if (aResult.isError()) {
    Serial.print("Firebase Error: ");
    Serial.println(aResult.error().message());
  }

  if (aResult.available()) {

  String response = aResult.c_str();

  Serial.print("Firebase Response: ");
  Serial.println(response);

  if (response.indexOf("\"startCommand\"") >= 0 &&
      response.indexOf("\"emergencyStop\"") >= 0) {

    processMission(response);
  }
}
}
