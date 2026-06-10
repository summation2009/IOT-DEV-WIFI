#include <Arduino.h>

// เลือกเปิด-ปิดฟีเจอร์ที่นี่
#define USE_SIM76XX
#define USE_Modbus_RS485
#define USE_ADS1X15
#define USE_Relay_Input
#define USE_OLED

/* ================= INCLUDE ================= */

#ifdef USE_ADS1X15
#include <Adafruit_ADS1X15.h>
Adafruit_ADS1115 ads; 
#endif

#ifdef USE_Modbus_RS485
#include "ModbusMaster.h"
ModbusMaster myModbus;
#endif

#ifdef USE_SIM76XX
#include <SIM76xx.h>
#include <GSMClient.h>
#include <PubSubClient.h>
GSMClient gsm_client;
PubSubClient client(gsm_client);
#endif

#ifdef USE_OLED
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
#endif

/* ================= VARIABLE ================= */

float Humi = 0, Temp = 0;
#ifdef USE_ADS1X15
float volts0, volts1, volts2, volts3;
#endif

#ifdef USE_Relay_Input
#define INPUT18 18
#define INPUT19 19
#define Relay1 26
#define Relay2 27
#define Relay3 32
#define Relay4 33
#endif

/* ================= OLED PAGE ================= */
#ifdef USE_OLED
int oledPage = 0;
unsigned long lastPageChange = 0;

void drawPage(){
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,0);

  if(oledPage==0){
    display.println(F("--- ADS Voltage ---"));
#ifdef USE_ADS1X15
    display.printf("A0: %.2f V\nA1: %.2f V\nA2: %.2f V\nA3: %.2f V", volts0, volts1, volts2, volts3);
#endif
  }
  else if(oledPage==1){
    display.println(F("--- Temp / Humi ---"));
    display.setCursor(0, 20);
    display.setTextSize(2);
    display.printf("T:%.1f C\nH:%.1f %%", Temp, Humi);
  }
  
  display.display();
}

void updateOLED(){
  if(millis() - lastPageChange > 6000){
    lastPageChange = millis();
    oledPage++;
    if(oledPage > 1) oledPage = 0;
    drawPage();
  }
}
#endif

/* ================= SENSOR READ FUNCTIONS ================= */

#ifdef USE_ADS1X15
void readADS(){
  volts0 = ads.computeVolts(ads.readADC_SingleEnded(0));
  volts1 = ads.computeVolts(ads.readADC_SingleEnded(1));
  volts2 = ads.computeVolts(ads.readADC_SingleEnded(2));
  volts3 = ads.computeVolts(ads.readADC_SingleEnded(3));
  
  Serial.printf("ADS -> A0:%.2fV, A1:%.2fV, A2:%.2fV, A3:%.2fV\n", volts0, volts1, volts2, volts3);
}
#endif

#ifdef USE_Modbus_RS485
void readRS485(){
  uint8_t result = myModbus.readHoldingRegisters(0, 2);
  if(result == myModbus.ku8MBSuccess){
    Humi = myModbus.getResponseBuffer(0)/10.0;
    Temp = myModbus.getResponseBuffer(1)/10.0;
    Serial.printf("Modbus -> Temp:%.1f, Humi:%.1f\n", Temp, Humi);
  } else {
    Serial.printf("Modbus Error: 0x%02X\n", result);
  }
}
#endif

/* ================= SETUP ================= */

void setup(){
  Serial.begin(115200);
  delay(1000);
  Serial.println(F("\n--- SYSTEM STARTING ---"));

#ifdef USE_OLED
  Wire.begin(21, 22);
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println(F("OLED: Failed (Check Address 0x3C/0x3D)"));
  } else {
    Serial.println(F("OLED: OK"));
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(20, 25);
    display.println(F("SYSTEM READY"));
    display.display();
  }
#endif

#ifdef USE_Relay_Input
  pinMode(Relay1, OUTPUT); 
  pinMode(Relay2, OUTPUT);
  pinMode(Relay3, OUTPUT); 
  pinMode(Relay4, OUTPUT);
  pinMode(INPUT18, INPUT_PULLUP);
  pinMode(INPUT19, INPUT_PULLUP);
  Serial.println(F("Relay Pins: Configured"));

  digitalWrite(Relay1, HIGH);
  digitalWrite(Relay2, HIGH);
  digitalWrite(Relay3, HIGH);
  digitalWrite(Relay4, HIGH);
#endif

#ifdef USE_Modbus_RS485
  Serial2.begin(9600, SERIAL_8N1, 16, 17);
  myModbus.begin(1, Serial2);
  Serial.println(F("Modbus: RS485 Started"));
#endif

#ifdef USE_ADS1X15
  if(!ads.begin()){
    Serial.println(F("ADS1X15: Not Found"));
  } else {
    Serial.println(F("ADS1X15: OK"));
  }
#endif

  Serial.println(F("--- Setup Complete ---\n"));
}

/* ================= LOOP ================= */

void loop(){
  Serial.println(F("--- Tick ---"));

#ifdef USE_ADS1X15
  readADS();
#endif

#ifdef USE_Modbus_RS485
  readRS485();
#endif

#ifdef USE_Relay_Input
  bool b18 = digitalRead(INPUT18) == LOW;
  bool b19 = digitalRead(INPUT19) == LOW;
  
  digitalWrite(Relay1, b18 ? LOW : HIGH);
  digitalWrite(Relay2, b18 ? LOW : HIGH);
  digitalWrite(Relay3, b19 ? LOW : HIGH);
  digitalWrite(Relay4, b19 ? LOW : HIGH);
  
  Serial.printf("Inputs -> IN18:%d, IN19:%d | Relays -> R1-4 toggled\n", !b18, !b19);
#endif

#ifdef USE_OLED
  updateOLED();
#endif

  delay(1000); // ปรับเป็น 1 วินาทีเพื่อให้ Serial Monitor อ่านง่ายขึ้น ไม่รัวเกินไป
}