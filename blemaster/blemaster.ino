#include <BLEDevice.h>
#include <BLEAdvertisedDevice.h>

// 🚨 IMPORTANT: Replace these UUIDs with the Service and Characteristic 
// UUIDs of the BLE Peripheral (Slave) device you want to connect to.
static BLEUUID serviceUUID("4fafc201-1fb5-459e-8fcc-c5c9c331914b");
static BLEUUID charUUID("beb5483e-36e1-4688-b7f5-ea07361b26a8");

static boolean doConnect = false;
static boolean connected = false;
static BLERemoteCharacteristic* pRemoteCharacteristic;
static BLEAdvertisedDevice* myDevice;

// --- 1. Connection Callbacks ---
class MyClientCallback : public BLEClientCallbacks {
  void onConnect(BLEClient* pClient) {
    Serial.println("Connected to Peripheral!");
    connected = true; // Set connected flag upon successful connection
  }

  void onDisconnect(BLEClient* pClient) {
    connected = false;
    Serial.println("Disconnected from Peripheral! Starting scan...");
    BLEDevice::getScan()->start(0); // Start scanning again upon disconnection
  }
};

// --- Connection Logic ---
bool connectToServer() {
    Serial.print("Forming a connection to ");
    Serial.println(myDevice->getAddress().toString().c_str());

    BLEClient* pClient  = BLEDevice::createClient();
    pClient->setClientCallbacks(new MyClientCallback());

    // Connect to the remote BLE Server.
    if (!pClient->connect(myDevice)) {
        Serial.println("Failed to connect!");
        return false;
    }
    Serial.println(" - Connected to server");

    // Obtain a reference to the service
    BLERemoteService* pRemoteService = pClient->getService(serviceUUID);
    if (pRemoteService == nullptr) {
      Serial.println("Failed to find service.");
      pClient->disconnect();
      return false;
    }

    // Obtain a reference to the characteristic
    pRemoteCharacteristic = pRemoteService->getCharacteristic(charUUID);
    if (pRemoteCharacteristic == nullptr) {
      Serial.println("Failed to find characteristic.");
      pClient->disconnect();
      return false;
    }

    return true;
}

// --- 2. Scanning Callbacks ---
class MyAdvertisedDeviceCallbacks: public BLEAdvertisedDeviceCallbacks {
  // Called for each advertising device found.
  void onResult(BLEAdvertisedDevice advertisedDevice) {
    Serial.print("Found Device: ");
    Serial.println(advertisedDevice.getName().c_str());

    // Check if the device advertises the service we are looking for.
    if (advertisedDevice.haveServiceUUID() && advertisedDevice.getServiceUUID().equals(serviceUUID)) {

      // Stop scanning once the target device is found
      BLEDevice::getScan()->stop();
      myDevice = new BLEAdvertisedDevice(advertisedDevice);
      doConnect = true; // Set flag to connect in the loop()
    }
  }
};

void setup() {
  Serial.begin(115200);
  Serial.println("Starting ESP32 BLE Central (Master)...");

  // Initialize BLE
  BLEDevice::init("");

  // Retrieve a Scanner and set the callback to receive scan results
  BLEScan* pBLEScan = BLEDevice::getScan();
  pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
  pBLEScan->setActiveScan(true); // Active scan to get quick results
  pBLEScan->start(0); // Start scanning forever (0 seconds)
}

void loop() {
  // --- A. Handle Connection Initiation ---
  if (doConnect) {
    if (connectToServer()) {
      Serial.println("Connection established successfully.");
    } else {
      Serial.println("Connection failed. Will try scanning again.");
      doConnect = false; // Reset flag
      BLEDevice::getScan()->start(0);
    }
    doConnect = false;
  }

  // --- B. Handle Communication ---
  if (connected) {
    // Read the characteristic value from the Peripheral
    String value = pRemoteCharacteristic->readValue().c_str();
    Serial.print("Read value from Peripheral: ");
    Serial.println(value.c_str());

    // You can also Write a value:
    // String message = "Hello from Master!";
    // pRemoteCharacteristic->writeValue(message.c_str(), message.length());
  }

  delay(1000); 
}
