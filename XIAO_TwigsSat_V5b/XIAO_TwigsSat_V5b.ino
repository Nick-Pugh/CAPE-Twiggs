

String name = "LoraSender_menue";
#include <SPI.h>
#include <Wire.h>
#include "LoRa.h"
#include <M2M_LM75A.h>  // temp sensor
#include <Adafruit_INA219.h>
#include <TinyGPS++.h>
Adafruit_INA219 ina219_1(0x40);
Adafruit_INA219 ina219_2(0x41);
Adafruit_INA219 ina219_3(0x45);
M2M_LM75A lm75a;                       // object temperaturesensor
TinyGPSPlus gps;                       // object for Tiny gps plus
static const uint32_t GPSBaud = 9600;  // data rate for gps
int caseNo;                            // menu index
int address = 0x43;                    // i2c device adress
int error;                             // i2c error
int regAdr;
int regValue;
float dataIn;          //  input byte
String dataInString;   // input string
bool flagMenu = true;  // print menu
bool flageTxCurrent;   // true => normal  false =>lonmg tx
int safe;              // safe = false v3 < 3.5
int counter = 0;
int i;
int burn_interval = 16000;  // time to entergise the burn resistor
float sfL;                  // spread factor
//float bwLo = 125000;// bandwidth
//float bwLo = 62000;
float bwLo = 31000;
//float freLo = 145.825E6;  // frequency
float freLo = 438E6;   // frequency
float hh;              // hour
float mm;              // munites
float ss;              // seconds
float lat;             // latitude
float lon;             // longititude
float altitude;        // atlitude
float rssis;           // this is signal sent from the gs and rx on the sat rx
float shuntVoltage_1;  // = ina219_1.getShuntVoltage_mV();
float busVoltage_1;    // = ina219_1.getBusVoltage_V();
float current_mA_1;
float current_mA_1_tot;        // = ina219_1.getCurrent_mA();
float loadVoltage_1;           //= busVoltage_1 + (shuntVoltage_1 / 1000);
float shuntVoltage_2;          // = ina219_2.getShuntVoltage_mV();
float busVoltage_2;            // = ina219_2.getBusVoltage_V();
float current_mA_2;            // = ina219_2.getCurrent_mA();
float loadVoltage_2;           // = busVoltage_2 + (shuntVoltage_2 / 1000);
float shuntVoltage_3;          // = ina219_2.getShuntVoltage_mV();
float busVoltage_3;            // = ina219_2.getBusVoltage_V();
float current_mA_3;            // = ina219_2.getCurrent_mA();
float loadVoltage_3;           // = busVoltage_2 + (shuntVoltage_2 / 1000);
int wag_flage = 1;             // 0 to stop wag
long time_to_beacon;           // reset beacon timer
long beacon_interval = 20000;  // time between beacons
long time_to_blink_1 = 1;      // reset blink #1
long blink_1_interval = 650;
bool led_state;     // condition of built_in Led
int blink_num = 1;  // how fast to blink #1
long time_to_blink_2 = 2;
int blink_2_interval = 200;  // how fast to blink #1
bool isr_flag = 0;
int blink_count = 0;  // # of short blinks
String rx_data;
////////////////////////// ******************************************
// *******************   *********************
void getGPS() {
  // This sketch displays information every time a new sentence is correctly encoded.
  while (Serial1.available() > 0) {
    if (gps.encode(Serial1.read())) {
      lat = (gps.location.lat());
      lon = (gps.location.lng());
      altitude = gps.altitude.meters();
    }
  }

  // if (millis() > 5000 && gps.charsProcessed() < 10) {
  //   Serial.println(F("No GPS detected: check wiring."));
  //  // while (true)
  //     ;
  // }
}

//  *******************************  ***************
void wag() {  // >>>>>>>>>>>>>>>>>>> to keep the wdt alive
  if (wag_flage == 1) {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();
  }
}
// **************************************************************
void cutCHK() {  // cutdown
  Serial.println("starting cutdown");
  digitalWrite(0, HIGH);
  delay(burn_interval);
  digitalWrite(0, LOW);
  burn_interval = burn_interval + 10000;
  Serial.println("stop cutdown>>>>>>>>>>>>>>>>>>>");
}
//  *******************************************************************
void pinCHK() {

  Serial.println("Comand to ping");
  send_packet();
}
//////  ****************************************************************
void read_ina() {
  shuntVoltage_1 = ina219_1.getShuntVoltage_mV();
  busVoltage_1 = ina219_1.getBusVoltage_V();
  current_mA_1_tot = 0;
  for (int k = 0; k < 10; k++) {  // adverage c1
    current_mA_1 = ina219_1.getCurrent_mA();
    current_mA_1_tot = current_mA_1_tot + current_mA_1;
  }
  current_mA_1 = (current_mA_1_tot / 10.0) * .5;
  loadVoltage_1 = busVoltage_1 + (shuntVoltage_1 / 1000);
  shuntVoltage_2 = ina219_2.getShuntVoltage_mV();
  busVoltage_2 = ina219_2.getBusVoltage_V();
  current_mA_2 = ina219_2.getCurrent_mA() * .5;
  loadVoltage_2 = busVoltage_2 + (shuntVoltage_2 / 1000);
  shuntVoltage_3 = ina219_3.getShuntVoltage_mV();
  busVoltage_3 = ina219_3.getBusVoltage_V();
  current_mA_3 = ina219_3.getCurrent_mA() * .5;
  loadVoltage_3 = busVoltage_3 + (shuntVoltage_3 / 1000);
  Serial.print("************************************");
  if (busVoltage_3 < 3.5) {
    Serial.println("in SAFE Mode");
    safe = 0;
  } else {
    Serial.println(" in Norrmal  Mode");
    safe = 1;
  }
  Serial.print(",");
  Serial.print(busVoltage_1);
  Serial.print(",");
  Serial.print(busVoltage_1);
  Serial.print(",");
  Serial.print(current_mA_1);
  Serial.print(",");
  Serial.print(busVoltage_2);
  Serial.print(",");
  Serial.print(current_mA_2);
  Serial.print(",");
  Serial.print(busVoltage_3);
  Serial.print(",");
  Serial.println(current_mA_3);
  Serial.println("Sensor 1:");
  Serial.print("Bus Voltage:   ");
  Serial.print(busVoltage_1);
  Serial.println(" V");
  Serial.print("Shunt Voltage: ");
  Serial.print(shuntVoltage_1);
  Serial.println(" mV");
  Serial.print("Load Voltage:  ");
  Serial.print(loadVoltage_1);
  Serial.println(" V");
  Serial.print("Current:       ");
  Serial.print(current_mA_1);
  Serial.println(" mA");
  Serial.println("");
  Serial.println("Sensor 2:");
  Serial.print("Bus Voltage:   ");
  Serial.print(busVoltage_2);
  Serial.println(" V");
  Serial.print("Shunt Voltage: ");
  Serial.print(shuntVoltage_2);
  Serial.println(" mV");
  Serial.print("Load Voltage:  ");
  Serial.print(loadVoltage_2);
  Serial.println(" V");
  Serial.print("Current:       ");
  Serial.print(current_mA_2);
  Serial.println(" mA");
  Serial.println("");
  Serial.println("Sensor 3:");
  Serial.print("Bus Voltage:   ");
  Serial.print(busVoltage_3);
  Serial.println(" V");
  Serial.print("Shunt Voltage: ");
  Serial.print(shuntVoltage_3);
  Serial.println(" mV");
  Serial.print("Load Voltage:  ");
  Serial.print(loadVoltage_3);
  Serial.println(" V");
  Serial.print("Current:       ");
  Serial.print(current_mA_3);
  Serial.println(" mA");
  Serial.println("");
}
// ***********************************************
void send_packet() {
  read_ina();
  Serial.print(F("Temperature in Celsius: "));
  Serial.print(lm75a.getTemperature());
  Serial.println(F(" *C"));
  Serial.print("MODE is: ");
  Serial.println(safe);
  Serial.print("Lat is: ");
  Serial.println(lat, 6);
  Serial.print("Lon is: ");
  Serial.println(lon, 6);
  Serial.print("Altitude is: ");
  Serial.print(altitude);
  Serial.println(" meters");
  Serial.print("Rssis is: ");
  Serial.print(rssis);
  Serial.println("-dbm");

  Serial.println("");
  Serial.print("The sf is: ");
  Serial.println(LoRa.getSpreadingFactor());
  Serial.print("the bandwidth is :");
  Serial.println(LoRa.getSignalBandwidth());
  Serial.println(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>");
  LoRa.beginPacket();
  wag();
  LoRa.print("w5ul-pugh");
  LoRa.print(" ,");
  LoRa.print(busVoltage_1);
  LoRa.print(" ,");
  LoRa.print(current_mA_1);
  LoRa.print(" ,");
  LoRa.print(busVoltage_2);
  LoRa.print(" ,");
  LoRa.print(current_mA_2);
  LoRa.print(" ,");
  LoRa.print(busVoltage_3);
  LoRa.print(" ,");
  LoRa.print(current_mA_3);

  LoRa.print(" ,");
  LoRa.print(lm75a.getTemperature());
  LoRa.print(" ,");
  LoRa.print(safe);
  LoRa.print(" ,");
  LoRa.print(lat, 6);
  LoRa.print(" ,");
  LoRa.print(lon, 6);
  LoRa.print(" ,");
  LoRa.print(altitude);
  LoRa.print(" ,");
  LoRa.print(rssis);  // this is signal sent from the gs and rx on the sat rx
  LoRa.endPacket();
  delay(10);
  if (flageTxCurrent == false) {
    for (int iii = 0; iii < 11; iii++) {
      Serial.println("  w5ul ***********************************************");
      Serial.print(iii);
      LoRa.beginPacket();
      delay(10);
      wag();
      LoRa.print("w5ul ***********************************************");
      LoRa.print("w5ul ***********************************************");
      delay(10);
      LoRa.endPacket();
      delay(10);
    }
  }
  counter++;
}
//  ************************************
void menu() {
  counter = 1;
  flushBuffer();
  Serial.println("   (1)  Frequency    ");
  Serial.println("   (2)  Spread Factor");
  Serial.println("   (3)  Bandwidth    ");
  Serial.println("   (4)  Dump Registors");
  Serial.println("   (5)  Write Register ");
  Serial.println("   (6)  Test Burn Resister");
  Serial.println("   (7)  True => normal Tx ");
  Serial.println("   (8)  False => long TX");
  Serial.println();
  Serial.print("Enter choice  ");
  getSerialInput();
  flushBuffer();
  caseNo = dataIn;
  switch (caseNo) {
    case 1:
      Serial.println("This is case 1");
      Serial.print("Enter variable Frequency in mhz ");
      getSerialInput();
      flushBuffer();
      freLo = 1000000 * dataIn;
      Serial.println();
      break;
    case 2:
      Serial.println(" This is case 2");
      Serial.print("enter the spread factor ");
      getSerialInput();
      flushBuffer();
      sfL = dataIn;
      Serial.println();
      break;
    case 3:
      Serial.println(" This is case 3");
      Serial.print("Enter the bamswidth ");
      getSerialInput();
      flushBuffer();
      bwLo = dataIn;
      Serial.print("BW is :");
      Serial.println(bwLo);
      break;
    case 4:
      Serial.println(" This is case 4");
      LoRa.dumpRegisters(Serial);
      menu();
      break;
    case 5:
      Serial.print("Enter the register adress ");
      getSerialInput();
      flushBuffer();
      regAdr = dataIn;
      Serial.println(regAdr);
      Serial.print("Enter the register value ");
      delay(100);
      getSerialInput();
      delay(100);
      flushBuffer();
      regValue = dataIn;
      Serial.println(regValue);
      break;
    case 6:
      Serial.println(" This case 6 test burn resistor");
      cutCHK();
      break;
    case 7:
      Serial.println(" Set to normal Tx Length");
      flageTxCurrent = true;  // normal tx length
      break;
    case 8:
      Serial.println(" Set to long Tx Length");
      flageTxCurrent = false;  // normal tx length
      break;
    default:
      Serial.println("No match try again");
  }
}
//*************************************************

int getSerialInput() {
  while (Serial.available() == 0)
    delay(100);
  dataIn = Serial.parseFloat();
  delay(100);
  Serial.println(dataIn);
}

//**********************************************
void flushBuffer() {
  while (!Serial.available() == 0) Serial.read();
}
//   ****************************
// void isr_rx()  // rx got a transmission
// {
//   blink_num = 2;
// }
//  ************************** rx_packet  *************************
void rx_packet() {
  rx_data = "";  //  clear buffer
  int packetSize = LoRa.parsePacket();
  //Serial.println(packetSize);
  if (packetSize) {
    while (LoRa.available()) {
      char ccc = LoRa.read();
      rx_data = rx_data + ccc;
    }
    Serial.println(">>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<*******");
    Serial.print("' with RSSI  this is signal sent from the gs and rx on the sat rx is: ");
    Serial.println(LoRa.packetRssi());
    rssis = LoRa.packetRssi();  // this is signal sent from the gs and rx on the sat rx
    Serial.print("rx_data>*  ");
    Serial.println(rx_data);



    //start_timer_com = millis();  // reset com timer
    digitalWrite(LED_BUILTIN, HIGH);
    delay(100);
    digitalWrite(LED_BUILTIN, LOW);

    digitalWrite(LED_BUILTIN, HIGH);
    delay(100);
    digitalWrite(LED_BUILTIN, LOW);

    digitalWrite(LED_BUILTIN, HIGH);
    delay(100);
    digitalWrite(LED_BUILTIN, LOW);
    digitalWrite(LED_BUILTIN, HIGH);
    delay(100);
    digitalWrite(LED_BUILTIN, LOW);

    digitalWrite(LED_BUILTIN, HIGH);
    delay(100);
    digitalWrite(LED_BUILTIN, LOW);



    Serial.println(rx_data);
    Serial.println(" the 11 14 substrubg is ");
    Serial.println(rx_data.substring(11, 14));

    if (rx_data.substring(11, 14) == "cut") {
      Serial.println("excuting cut down @319");
      cutCHK();
    }
    if (rx_data.substring(11, 14) == "pin") {
      Serial.println("excuting ping command ***");
      pinCHK();
      blink_num = 2;  // blink 20 times
      //delay(5000);
      //ping();
    }

    if (rx_data.substring(9, 12) == "ran") {
      Serial.println("excuting range command");
      //range();
    }

    if (rx_data.substring(7, 11) == "read") {
      Serial.println("excuting cut down");
      Serial.println("reading sd ");
    }

    delay(10);
    rx_data = "";
  }
}
//*************************************
void setup() {
  pinMode(0, OUTPUT);  // burn resistor
  digitalWrite(0, LOW);
  pinMode(2, INPUT_PULLUP);  // hold of LoRa
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  wag();
  Serial.begin(115200);
  Serial1.begin(9600);  // GPS serial pt
                        //delay(4000);
  Serial.println("Starting  up");
  Serial.println(__FILE__);
  lm75a.begin();
  Serial.println(F("M2M_LM75A - Basic usage"));
  for (i == 0; i > 9; i++) {
    wag();
  }
  digitalWrite(LED_BUILTIN, LOW);
  digitalWrite(LED_BUILTIN, HIGH);
  digitalWrite(LED_BUILTIN, LOW);
  digitalWrite(LED_BUILTIN, HIGH);
  digitalWrite(LED_BUILTIN, LOW);
  digitalWrite(LED_BUILTIN, HIGH);
  digitalWrite(LED_BUILTIN, LOW);
  digitalWrite(LED_BUILTIN, HIGH);
  digitalWrite(LED_BUILTIN, LOW);
  freLo = 438e6;
  sfL = 7;
  //bwLo = 125000;
  //bwLo = 62000;
  //bwLo = 31700;
  flagMenu = false;
  flageTxCurrent = true;  // normal tx length

  if (!ina219_1.begin() || !ina219_2.begin() || !ina219_3.begin()) {
    Serial.println("Failed to find INA219 chip");
  } else {
    Serial.println(" INA are working");
  }
  ina219_1.setCalibration_32V_1A();
  ina219_2.setCalibration_32V_1A();
  ina219_3.setCalibration_32V_1A();
  Serial.println(F("DeviceExample.ino"));
  Serial.println(F("A simple demonstration of TinyGPSPlus with an attached GPS module"));
  Serial.print(F("Testing TinyGPSPlus library v. "));
  Serial.println(TinyGPSPlus::libraryVersion());
  Serial.println(F("by Mikal Hart"));
  Serial.println();
  LoRa.begin(freLo);
  LoRa.setSignalBandwidth(bwLo);
  LoRa.setSpreadingFactor(sfL);
  LoRa.receive();
}
//**************           ********************            ********
void loop() {
  if (Serial.available() == 0)  // don't print menu
  {
    flagMenu = false;
  } else {
    flagMenu = true;
  }
  getGPS();
  wag();
  if (flagMenu == true) menu();
  long bw = LoRa.getSignalBandwidth();
  int sf1 = LoRa.getSpreadingFactor();
  wag();
  if (millis() - time_to_beacon > beacon_interval) {
    send_packet();
    time_to_beacon = millis();
    delay(10);
  }

  if (millis() - time_to_blink_1 > blink_1_interval && blink_num == 1) {
    digitalWrite(LED_BUILTIN, led_state);
    led_state = !led_state;
    time_to_blink_1 = millis();
  }
  // Serial.print("chk for ping  ");
  // Serial.print(millis() - time_to_blink_1 > blink_2_interval);
  // Serial.print("  blink_num  ");
  // Serial.println(blink_num);

  if (millis() - time_to_blink_1 > blink_2_interval && blink_num == 2) {
    //Serial.println("in blink 2 loop************************");
    digitalWrite(LED_BUILTIN, led_state);
    led_state = !led_state;
    time_to_blink_1 = millis();
    blink_count++;
    if (blink_count > 50) {
      blink_count = 0;
      blink_num = 1;
      Serial.println("blink countt resett  >>>>>>>>>>>>>>>>>");
    }
  }
  rx_packet();
}

/*     /////////////////////////////////////////////////////
Changed adr to temp sensor
25 02 24
XIAO_TwigsSat_V5b


*/
