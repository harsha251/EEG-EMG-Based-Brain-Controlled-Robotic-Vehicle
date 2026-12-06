#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <Preferences.h>

Preferences preferences;

// BLE UUIDs - DO NOT CHANGE
#define SERVICE_UUID "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID_1 "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define CHARACTERISTIC_UUID_2 "1c95d5e3-d8f7-413a-bf3d-7a2e5d7be87e"

// =====================================================
// ESP32-C3 MOTOR PINS
// Only these 4 pins are changed from the original C6 code
// =====================================================

const int PIN_L_FWD = 3;   // D1 / GPIO3
const int PIN_L_BWD = 4;   // D2 / GPIO4
const int PIN_R_FWD = 5;   // D3 / GPIO5
const int PIN_R_BWD = 6;   // D4 / GPIO6

// PWM settings - unchanged
const int PWM_FREQ = 25000;
const int PWM_RESOLUTION = 8;
const int MOTOR_PWM = 200;

// BLE variables
BLEClient* pClient = nullptr;
BLERemoteCharacteristic* pRemoteCharacteristic1 = nullptr;
BLERemoteCharacteristic* pRemoteCharacteristic2 = nullptr;

bool deviceConnected = false;
bool doConnect = false;

String targetMac = "";

BLEAdvertisedDevice* myDevice = nullptr;

BLEUUID serviceUUID(SERVICE_UUID);
BLEUUID charUUID1(CHARACTERISTIC_UUID_1);
BLEUUID charUUID2(CHARACTERISTIC_UUID_2);

// =====================================================
// MOTOR FUNCTIONS
// =====================================================

void stopMotors() {
  ledcWrite(PIN_L_FWD, 0);
  ledcWrite(PIN_L_BWD, 0);
  ledcWrite(PIN_R_FWD, 0);
  ledcWrite(PIN_R_BWD, 0);
}

void moveForward() {
  ledcWrite(PIN_L_FWD, MOTOR_PWM);
  ledcWrite(PIN_L_BWD, 0);
  ledcWrite(PIN_R_FWD, MOTOR_PWM);
  ledcWrite(PIN_R_BWD, 0);
}

void moveBackward() {
  ledcWrite(PIN_L_FWD, 0);
  ledcWrite(PIN_L_BWD, MOTOR_PWM);
  ledcWrite(PIN_R_FWD, 0);
  ledcWrite(PIN_R_BWD, MOTOR_PWM);
}

void turnLeft() {
  ledcWrite(PIN_L_FWD, 0);
  ledcWrite(PIN_L_BWD, MOTOR_PWM);
  ledcWrite(PIN_R_FWD, MOTOR_PWM);
  ledcWrite(PIN_R_BWD, 0);
}

void turnRight() {
  ledcWrite(PIN_L_FWD, MOTOR_PWM);
  ledcWrite(PIN_L_BWD, 0);
  ledcWrite(PIN_R_FWD, 0);
  ledcWrite(PIN_R_BWD, MOTOR_PWM);
}

// =====================================================
// BLE CALLBACK
// =====================================================

class MyClientCallback : public BLEClientCallbacks {
  void onConnect(BLEClient* pclient) {
    deviceConnected = true;
    Serial.println("BLE Connected");
  }

  void onDisconnect(BLEClient* pclient) {
    deviceConnected = false;
    Serial.println("BLE Disconnected");
  }
};

// =====================================================
// RECEIVED DATA CALLBACK
// =====================================================

static void notifyCallback(
  BLERemoteCharacteristic* pBLERemoteCharacteristic,
  uint8_t* pData,
  size_t length,
  bool isNotify) {

  if (length == 0) {
    return;
  }

  int command = pData[0];

  Serial.print("Received command: ");
  Serial.println(command);

  switch (command) {

    case 1:
      turnLeft();
      Serial.println("LEFT");
      break;

    case 2:
      turnRight();
      Serial.println("RIGHT");
      break;

    case 3:
      moveForward();
      Serial.println("FORWARD");
      break;

    case 4:
      moveBackward();
      Serial.println("BACKWARD");
      break;

    default:
      stopMotors();
      Serial.println("STOP");
      break;
  }
}

// =====================================================
// CONNECT TO BLE SERVER
// =====================================================

bool connectToServer() {

  if (myDevice == nullptr) {
    return false;
  }

  Serial.println("Connecting to BLE server...");

  pClient = BLEDevice::createClient();
  pClient->setClientCallbacks(new MyClientCallback());

  if (!pClient->connect(myDevice)) {
    Serial.println("Failed to connect");
    return false;
  }

  Serial.println("Connected to BLE server");

  BLERemoteService* pRemoteService =
    pClient->getService(serviceUUID);

  if (pRemoteService == nullptr) {
    Serial.println("Failed to find service");
    pClient->disconnect();
    return false;
  }

  pRemoteCharacteristic1 =
    pRemoteService->getCharacteristic(charUUID1);

  pRemoteCharacteristic2 =
    pRemoteService->getCharacteristic(charUUID2);

  if (pRemoteCharacteristic1 == nullptr) {
    Serial.println("Failed to find characteristic 1");
    pClient->disconnect();
    return false;
  }

  if (pRemoteCharacteristic1->canNotify()) {
    pRemoteCharacteristic1->registerForNotify(notifyCallback);
  }

  if (pRemoteCharacteristic2 != nullptr) {
    if (pRemoteCharacteristic2->canNotify()) {
      pRemoteCharacteristic2->registerForNotify(notifyCallback);
    }
  }

  deviceConnected = true;

  Serial.println("BLE connection successful");

  return true;
}

// =====================================================
// BLE SCAN CALLBACK
// =====================================================

class MyAdvertisedDeviceCallbacks : public BLEAdvertisedDeviceCallbacks {

  void onResult(BLEAdvertisedDevice advertisedDevice) {

    String foundAddress =
      advertisedDevice.getAddress().toString().c_str();

    foundAddress.toLowerCase();

    Serial.print("Found BLE device: ");
    Serial.println(foundAddress);

   if (targetMac.length() > 0 &&
    foundAddress == targetMac) {

  Serial.println("Target device found!");

  // Stop scanning before connecting
  BLEDevice::getScan()->stop();

  myDevice =
    new BLEAdvertisedDevice(advertisedDevice);

  doConnect = true;
}
  }
};

// =====================================================
// START BLE SCAN
// =====================================================

void startScan() {

  Serial.println("Scanning for BLE device...");

  BLEScan* pBLEScan = BLEDevice::getScan();

  pBLEScan->setAdvertisedDeviceCallbacks(
    new MyAdvertisedDeviceCallbacks());

  pBLEScan->setActiveScan(true);

  pBLEScan->start(5, false);
}

// =====================================================
// SETUP
// =====================================================

void setup() {

  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println("BLE BCI CAR - ESP32-C3 RECEIVER");
  Serial.println("================================");

  // Motor pins
  pinMode(PIN_L_FWD, OUTPUT);
  pinMode(PIN_L_BWD, OUTPUT);
  pinMode(PIN_R_FWD, OUTPUT);
  pinMode(PIN_R_BWD, OUTPUT);

  // PWM - unchanged
  ledcAttachChannel(
    PIN_L_FWD,
    PWM_FREQ,
    PWM_RESOLUTION,
    0
  );

  ledcAttachChannel(
    PIN_L_BWD,
    PWM_FREQ,
    PWM_RESOLUTION,
    1
  );

  ledcAttachChannel(
    PIN_R_FWD,
    PWM_FREQ,
    PWM_RESOLUTION,
    2
  );

  ledcAttachChannel(
    PIN_R_BWD,
    PWM_FREQ,
    PWM_RESOLUTION,
    3
  );

  stopMotors();

  // Preferences
  preferences.begin("ble-car", false);

  targetMac =
    preferences.getString("mac", "");

  targetMac.toLowerCase();

  BLEDevice::init("BLE-BCI-Car");

  Serial.println("BLE initialized");

  if (targetMac.length() > 0) {

    Serial.print("Saved target MAC: ");
    Serial.println(targetMac);

    startScan();

  } else {

    Serial.println("MAC : (not set)");
    Serial.println();
    Serial.println("Use:");
    Serial.println("set mac xx:xx:xx:xx:xx:xx");
    Serial.println("remove mac");
    Serial.println("status");
  }
}

// =====================================================
// LOOP
// =====================================================

void loop() {

  // Serial commands
  if (Serial.available()) {

    String command = Serial.readStringUntil('\n');

    command.trim();

    command.toLowerCase();

    if (command.startsWith("set mac ")) {

      String mac = command.substring(8);

      mac.trim();

      targetMac = mac;

      preferences.putString("mac", targetMac);

      Serial.print("MAC saved: ");
      Serial.println(targetMac);

      startScan();

    }

    else if (command == "remove mac") {

      preferences.remove("mac");

      targetMac = "";

      Serial.println("MAC removed");

      stopMotors();
    }

    else if (command == "status") {

      Serial.println();
      Serial.println("========== STATUS ==========");

      Serial.print("MAC : ");

      if (targetMac.length() > 0) {
        Serial.println(targetMac);
      } else {
        Serial.println("(not set)");
      }

      Serial.print("BLE : ");

      if (deviceConnected) {
        Serial.println("Connected");
      } else {
        Serial.println("Disconnected");
      }

      Serial.println("Motors : LOCKED (serial active)");
      Serial.print("PWM : ");
      Serial.print(MOTOR_PWM);
      Serial.println(" / 255");

      Serial.println("============================");
    }
  }

  // Safety:
  // Motors stay stopped while Serial Monitor is active
  if (Serial) {
    stopMotors();
  }

  // Connect when target is found
  if (doConnect) {

    doConnect = false;

    if (connectToServer()) {
      Serial.println("Ready for BLE commands");
    }

    else {
      Serial.println("Connection failed");
    }
  }

  delay(10);
}