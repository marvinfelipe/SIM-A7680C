
#define TINY_GSM_MODEM_SIM7600    // SIM7600 AT instruction is compatible with A7680C
#define SerialAT Serial1
#define SerialMon Serial
#define TINY_GSM_USE_GPRS true
#define TINY_GSM_USE_SMS true // Enable SMS functionality
#include <TinyGsmClient.h>
#define RXD2 16     
#define TXD2 17     
#define powerPin 23 
char a, b;
const char apn[]       = "internet"; // Change this to your carrier's APN
// SMS recipient and message
const char* recipientNumber = "+639939087828";
const char* message = "gago ka, gina texan ka subong ka pc ko HAHAHAHAHAH"; 
#ifdef DUMP_AT_COMMANDS
#include <StreamDebugger.h>
StreamDebugger debugger(SerialAT, SerialMon);
TinyGsm         modem(debugger);
#else
TinyGsm         modem(SerialAT);
#endif
TinyGsmClient client(modem);
// Add DBG macro definition
#define DBG(x) Serial.println(x)
void testATCommunication() {
  Serial.println("Testing AT communication...");
  // Test different baud rates
  int baudRates[] = {9600, 19200, 38400, 57600, 115200};
  for (int i = 0; i < 5; i++) {
    Serial.print("Testing baud rate: ");
    Serial.println(baudRates[i]);
    SerialAT.begin(baudRates[i], SERIAL_8N1, RXD2, TXD2);
    delay(1000);
    // Send AT command
    SerialAT.println("AT");
    unsigned long startTime = millis();
    String response = "";
    while (millis() - startTime < 3000) { // 3 second timeout
      if (SerialAT.available()) {
        response += (char)SerialAT.read();
      }
    }
    Serial.print("Response: ");
    Serial.println(response);
    if (response.indexOf("OK") != -1) {
      Serial.println("SUCCESS! Module is responding at " + String(baudRates[i]) + " baud");
      return;
    }
    delay(1000);
  }
  Serial.println("No response from module at any baud rate");
}
void powerCycle() {
  Serial.println("Power cycling module...");
  // Method 1: Try standard power cycle
  digitalWrite(powerPin, HIGH);
  delay(100);
  digitalWrite(powerPin, LOW);
  delay(1500);  // Hold for 1.5 seconds
  digitalWrite(powerPin, HIGH);
  delay(3000);  // Wait 3 seconds
  // Method 2: If that doesn't work, try longer pulse
  Serial.println("Trying longer power pulse...");
  digitalWrite(powerPin, HIGH);
  delay(100);
  digitalWrite(powerPin, LOW);
  delay(3000);  // Hold for 3 seconds
  digitalWrite(powerPin, HIGH);
  delay(5000);  // Wait 5 seconds
}
void setup() {
  Serial.begin(115200);
  pinMode(powerPin, OUTPUT);
  Serial.println("\n=== A7680C ESP32 Diagnostic ===");
  // First power cycle
  powerCycle();
  // Test AT communication
  testATCommunication();
  // Set to 115200 baud for TinyGSM
  SerialAT.begin(115200, SERIAL_8N1, RXD2, TXD2);
  delay(1000);
  Serial.println("Starting TinyGSM initialization...");
  DBG("Initializing modem...");
  // Try multiple initialization attempts
  bool initialized = false;
  for (int attempt = 1; attempt <= 3; attempt++) {
    Serial.print("Initialization attempt ");
    Serial.print(attempt);
    Serial.println("/3");
    if (modem.init()) {
      Serial.println("Modem initialized successfully!");
      initialized = true;
      break;
    } else {
      Serial.println("Init failed, trying restart...");
      if (modem.restart()) {
        Serial.println("Restart successful!");
        initialized = true;
        break;
      } else {
        Serial.println("Restart failed");
        if (attempt < 3) {
          Serial.println("Trying power cycle...");
          powerCycle();
        }
      }
    }
  }
  if (!initialized) {
    Serial.println("FAILED: Could not initialize modem after all attempts");
    Serial.println("Please check:");
    Serial.println("1. Wiring connections");
    Serial.println("2. Power supply (needs 2A+ capability)");
    Serial.println("3. SIM card insertion");
    Serial.println("4. Antenna connection");
    while (true) {
      delay(1000);
    }
  }
  String name = modem.getModemName();
  Serial.print("Modem Name: ");
  Serial.println(name);
  String modemInfo = modem.getModemInfo();
  Serial.print("Modem Info: ");
  Serial.println(modemInfo);
  Serial.print("Waiting for network...");
  // Increased timeout for network registration, as it can take time
  if (!modem.waitForNetwork(60000L)) { // 60 seconds timeout
    Serial.println(" FAIL: Network registration failed or timed out.");
    Serial.println("Please check SIM card, antenna, and network coverage.");
    delay(10000);
    return;
  }
  Serial.println(" SUCCESS: Network registered.");
  if (modem.isNetworkConnected()) {
    Serial.println("Network connected");
  }
  // GPRS connection parameters are usually set after network registration
  Serial.print(F("Connecting to GPRS/LTE (APN: "));
  Serial.print(apn);
  Serial.print(F(")..."));
  if (!modem.gprsConnect(apn)) {
    Serial.println(" FAIL: GPRS/LTE connection failed.");
    delay(10000);
    return;
  }
  Serial.println(" SUCCESS: GPRS/LTE connected.");
  if (modem.isGprsConnected()) {
    Serial.println("LTE module connected");
  }
  // --- SMS Sending Logic ---
  Serial.println("\nAttempting to send SMS...");
  if (modem.sendSMS(recipientNumber, message)) {
    Serial.println("SMS sent successfully!");
  } else {
    Serial.println("Failed to send SMS.");
  }
  // --- End SMS Sending Logic ---
  Serial.println("\nEnter Standard AT commands like AT, AT+CPIN?, AT+CCLK?, etc.");
  Serial.println("SELECT SERIAL PORT MONITOR AS \"BOTH NL & CR\" TO VIEW COMMAND RESPONSE CORRECTLY IF YOU ARE USING ARDUINO IDE");
  Serial.println("Refer A7680C series datasheet for entire list of commands");
  Serial.println("Understand the AT Commands properly");
  Serial.println("Incorrect AT commands can corrupt the 4G module memory!!!");
}
void loop() {
  if (Serial.available() > 0) { // read AT commands from user Serial port and send to the Module
    a = Serial.read();
    SerialAT.write(a);
  }
  if (SerialAT.available() > 0) { //read Response commands from module and send to user Serial Port
    b = SerialAT.read();
    Serial.write(b);
  }
}
