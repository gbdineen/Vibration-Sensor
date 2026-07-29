
// Basic demo for accelerometer readings from Adafruit LIS3DH

#include <Wire.h>
#include <SPI.h>
#include <Adafruit_LIS3DH.h>
#include <Adafruit_Sensor.h>
#include <PubSubClient.h> // For MQTT
#include <WiFi.h>
#include <ArduinoJson.h>

// Used for software SPI
#define LIS3DH_CLK 13
#define LIS3DH_MISO 12
#define LIS3DH_MOSI 11
// Used for hardware & software SPI
#define LIS3DH_CS 10

const char *ssid = "Cedar Basecamp";
const char *password = "N1mbl3Sh@rk";
const char* hostname = "circle_light_1";
WiFiClient wifiClient;
PubSubClient mqttClient;

// MQTT broker details
const char *mqttHostIP = "homeassistant.local";
const char *mqtt_broker = mqttHostIP;
const int mqtt_port = 1883; // Or 8883 for SSL/TLS
const char *mqtt_client_id = "vibration_sensor_1";
const char *mqttUN = "cedar_mqtt";
const char *mqttPW = "basecamp";
int lastReconnectAttempt = 0;
bool firstStart = true;
const char* mqtt_topic = "sensor/data";

  
float windowMax = 0;
unsigned long windowStart = millis();
const unsigned long windowMs = 200;

float magnitude;
float deviation;

float lis_x;
float lis_y;
float lis_z;

int count = 0;

// I2C
Adafruit_LIS3DH lis = Adafruit_LIS3DH();

void sendJsonData(float json_x, float json_y, float json_z, float wm, float d) {
  // 1. Create the JSON document structure
  JsonDocument doc; // Use StaticJsonDocument<256> doc; if using ArduinoJson v6
  
  // 2. Populate data fields
  // doc["sensor_id"] = "ESP32_01";
  // doc["temperature"] = 24.5;
  // doc["humidity"] = 60;

 

  doc["X"] = json_x;
  doc["Y"] = json_y;
  doc["Z"] = json_z;
  doc["deviation"] = d;
  doc["windowMax"] = wm;

  // 3. Measure layout length and create the char buffer
  char buffer[256];
  
  // 4. Serialize JSON into the char array buffer
  // size_t n = serializeJson(doc, buffer);
  serializeJson(doc, buffer);

  // 5. Publish to the MQTT broker using the buffer size for optimization
  // bool success = mqttClient.publish("test_json", buffer, n);
  bool success = mqttClient.publish("test_json", buffer);
  

  if (success) {
    Serial.print("Published JSON successfully: ");
    Serial.println(buffer);
  } else {
    Serial.println("MQTT Publish failed! Check payload size or connection status.");
  }
}

bool mqttReconnect() {
  if (mqttClient.connect(mqtt_client_id, mqttUN, mqttPW)) {
    // Serial.println("MQTT connected");
    // Once connected, publish an announcement...

    std::string clientIdStr = mqtt_client_id;
    std::string connectMsg = "MQTT client " + clientIdStr + " connected";

    mqttClient.publish("mqttStatus",connectMsg.c_str());

  }
  return mqttClient.connected();
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  JsonDocument doc;

  DeserializationError error = deserializeJson(doc, payload);
  if (error)
  {
      Serial.print(F("deserializeJson() failed: "));
      Serial.println(error.c_str());
      return;
  }

  serializeJsonPretty(doc, Serial);

}



void setup(void) {

  Serial.begin(115200);

  if (! lis.begin(0x18)) {   // change this to 0x19 for alternative i2c address
    Serial.println("Couldnt start");
    while (1) yield();
  }

  Serial.begin(115200);
  while (!Serial) delay(10);     // will pause Zero, Leonardo, etc until serial console opens

  Serial.println("LIS3DH test!");

  if (! lis.begin(0x18)) {   // change this to 0x19 for alternative i2c address
    Serial.println("Couldnt start");
    while (1) yield();
  }
  Serial.println("LIS3DH found!");

  // lis.setRange(LIS3DH_RANGE_4_G);   // 2, 4, 8 or 16 G!

  Serial.print("Range = "); Serial.print(2 << lis.getRange());
  Serial.println("G");

  // lis.setPerformanceMode(LIS3DH_MODE_LOW_POWER);
  Serial.print("Performance mode set to: ");
  switch (lis.getPerformanceMode()) {
    case LIS3DH_MODE_NORMAL: Serial.println("Normal 10bit"); break;
    case LIS3DH_MODE_LOW_POWER: Serial.println("Low Power 8bit"); break;
    case LIS3DH_MODE_HIGH_RESOLUTION: Serial.println("High Resolution 12bit"); break;
  }

  // lis.setDataRate(LIS3DH_DATARATE_50_HZ);
  Serial.print("Data rate set to: ");
  switch (lis.getDataRate()) {
    case LIS3DH_DATARATE_1_HZ: Serial.println("1 Hz"); break;
    case LIS3DH_DATARATE_10_HZ: Serial.println("10 Hz"); break;
    case LIS3DH_DATARATE_25_HZ: Serial.println("25 Hz"); break;
    case LIS3DH_DATARATE_50_HZ: Serial.println("50 Hz"); break;
    case LIS3DH_DATARATE_100_HZ: Serial.println("100 Hz"); break;
    case LIS3DH_DATARATE_200_HZ: Serial.println("200 Hz"); break;
    case LIS3DH_DATARATE_400_HZ: Serial.println("400 Hz"); break;

    case LIS3DH_DATARATE_POWERDOWN: Serial.println("Powered Down"); break;
    case LIS3DH_DATARATE_LOWPOWER_5KHZ: Serial.println("5 Khz Low Power"); break;
    case LIS3DH_DATARATE_LOWPOWER_1K6HZ: Serial.println("1.6 Khz Low Power"); break;
  }
  // WiFi.begin(ssid, password);
  // while (WiFi.status() != WL_CONNECTED) {
  //     delay(500);
  //     Serial.println("Connecting to WiFi...");
  // }
  // Serial.println("Connected to WiFi");
  // Serial.println(WiFi.localIP()); 

  // mqttClient.setClient(wifiClient);
  // mqttClient.setServer(mqtt_broker, mqtt_port);
  // mqttClient.setCallback(mqttCallback);

  // lis.setDataRate(LIS3DH_DATARATE_400_HZ);
}

void loop() {

  lis.read();      // get X Y and Z data at once
  // Then print out the raw data
  Serial.print("X:  "); Serial.print(lis.x);
  Serial.print("  \tY:  "); Serial.print(lis.y);
  Serial.print("  \tZ:  "); Serial.print(lis.z);

  /* Or....get a new sensor event, normalized */
  sensors_event_t event;
  lis.getEvent(&event);

  /* Display the results (acceleration is measured in m/s^2) */
  Serial.print("\t\tX: "); Serial.print(event.acceleration.x);
  Serial.print(" \tY: "); Serial.print(event.acceleration.y);
  Serial.print(" \tZ: "); Serial.print(event.acceleration.z);
  Serial.println(" m/s^2 ");

  Serial.println();

  delay(200);

  //  lis.read();  // populates lis.x_g / y_g / z_g in units of g

  // float x = lis.x_g;
  // float y = lis.y_g;
  // float z = lis.z_g;

  // float magnitude = sqrt(x * x + y * y + z * z);
  // float deviation = fabs(magnitude - 1.0);  // now actually ~0 at rest

  // if (deviation > windowMax) windowMax = deviation;

  // if (millis() - windowStart >= windowMs) {
  //   Serial.print(">");
  //   Serial.print("X:"); Serial.print(x, 3); Serial.print(",");
  //   Serial.print("Y:"); Serial.print(y, 3); Serial.print(",");
  //   Serial.print("Z:"); Serial.print(z, 3); Serial.print(",");
  //   Serial.print("mag:"); Serial.print(magnitude, 4);
  //   Serial.print(",dev:"); Serial.print(deviation, 4);
  //   Serial.print(",windowMax:"); Serial.println(windowMax, 4);
  //   windowMax = 0;
  //   windowStart = millis();
  // }

  // lis.read();  // populates lis.x_g / y_g / z_g in units of g

  // lis_x = lis.x_g;
  // lis_y = lis.y_g;
  // lis_z = lis.z_g;

  // magnitude = sqrt(lis_x * lis_x + lis_y * lis_y + lis_z * lis_z);
  // deviation = fabs(magnitude - 1.0);  // now actually ~0 at rest

  // if (deviation > windowMax) windowMax = deviation;

  // if (millis() - windowStart >= windowMs) {
  //   Serial.print(">");
  //   Serial.print("X:"); Serial.print(lis_x, 3); Serial.print(",");
  //   Serial.print("Y:"); Serial.print(lis_x, 3); Serial.print(",");
  //   Serial.print("Z:"); Serial.print(lis_x, 3); Serial.print(",");
  //   Serial.print("mag:"); Serial.print(magnitude, 4);
  //   Serial.print(",dev:"); Serial.print(deviation, 4);
  //   Serial.print(",windowMax:"); Serial.println(windowMax, 4);
  //   windowMax = 0;
  //   windowStart = millis();
  //   // sendJsonData(lis_x,lis_y,lis_z,windowMax,deviation);
  // }
  

  // if (!mqttClient.connected()) {
  //   mqttReconnect();
  // }
  // mqttClient.loop();


}
