#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h> // For descriptor

// 🚨 IMPORTANT: These UUIDs MUST MATCH the ones in your BLE Central (Master) code.
// The Service UUID
static BLEUUID serviceUUID("4fafc201-1fb5-459e-8fcc-c5c9c331914b");
// The Characteristic UUID (Read/Write/Notify)
static BLEUUID charUUID("beb5483e-36e1-4688-b7f5-ea07361b26a8"); 

// Pointers to the server and characteristic objects
BLEServer* pServer = NULL;
BLECharacteristic* pCharacteristic = NULL;
bool deviceConnected = false;

// --- 1. Server Connection Callbacks ---
class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
      deviceConnected = true;
      Serial.println("Master connected!");
    }

    void onDisconnect(BLEServer* pServer) {
      deviceConnected = false;
      Serial.println("Master disconnected. Starting advertising...");
      // Restart advertising so the Master can find us again
      pServer->startAdvertising(); 
    }
};

// --- 2. Characteristic Read/Write Callbacks ---
class MyCallbacks: public BLECharacteristicCallbacks {
    // Called when the Master writes a value to this characteristic
    void onWrite(BLECharacteristic *pCharacteristic) {
      String value = pCharacteristic->getValue();

      if (value.length() > 0) {
        Serial.print("Received from Master: ");
        for (int i = 0; i < value.length(); i++)
          Serial.print(value[i]);
        Serial.println();
      }
    }

    // Called when the Master reads a value from this characteristic
    void onRead(BLECharacteristic *pCharacteristic) {
      Serial.println("Master initiated a Read.");
      // Optional: Update the value before it's read by the Master
      // pCharacteristic->setValue("New Data!");
    }
};

void setup() {
  Serial.begin(115200);
  Serial.println("Starting BLE Peripheral (Server)...");

  // Create the BLE Device
  BLEDevice::init("ESP32_Slave_Server"); // Name your device

  // Create the BLE Server
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // Create the BLE Service
  BLEService *pService = pServer->createService(serviceUUID);

  // Create a BLE Characteristic
  pCharacteristic = pService->createCharacteristic(
                      charUUID,
                      BLECharacteristic::PROPERTY_READ |
                      BLECharacteristic::PROPERTY_WRITE |
                      BLECharacteristic::PROPERTY_NOTIFY // Allows the server to push updates
                    );
  
  // Set the initial value and callbacks
  pCharacteristic->setValue("Hello from Slave!");
  pCharacteristic->setCallbacks(new MyCallbacks());

  // Start the service
  pService->start();

  // Start advertising (to allow the Master to find and connect)
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(serviceUUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);  // helps with iPhone connection
  pAdvertising->setMinPreferred(0x12);
  BLEDevice::startAdvertising();
  Serial.println("Waiting for Master to connect...");
}

void loop() {
  // If a Master is connected, we can send notifications (push data)
  if (deviceConnected) {
    // Example: Send an increasing counter value every 2 seconds
    static int counter = 0;
    String value = "Count: " + String(counter++);
    
    // Set the value and notify the connected Master
    pCharacteristic->setValue(value.c_str());
    pCharacteristic->notify(); 
    Serial.print("Notified Master: ");
    Serial.println(value);

    delay(2000); // Wait 2 seconds between notifications
  }
}
