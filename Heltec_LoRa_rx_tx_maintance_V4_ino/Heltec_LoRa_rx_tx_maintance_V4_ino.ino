#include <Arduino_JSON.h>
#include <WiFiManager.h>
#include "config.h"
// #include <assert.h>
// This is a test GIT changeit 

/**
 * Send and receive LoRa-modulation packets with a sequence number, showing RSSI
 * and SNR for received packets on the little display.
 *
 * Note that while this send and received using LoRa modulation, it does not do
 * LoRaWAN. For that, see the LoRaWAN_TTN example.
 *
 * This works on the stick, but the output on the screen gets cut off.
*/



// Turns the 'PRG' button into the power button, long press is off
#define HELTEC_POWER_BUTTON  // must be before "#include <heltec_unofficial.h>"
//#include "heltec_unoffical_new.h"
#include <heltec_unofficial.h>
// Pause between transmited packets in seconds.
// Set to zero to only transmit a packet when pressing the user button
// Will not exceed 1% duty cycle, even if you set a lower value.
#define PAUSE 2

// Frequency in MHz. Keep the decimal point to designate float.
// Check your own rules and regulations to see what is legal where you are.
#define FREQUENCY 438  // for Europe
// #define FREQUENCY           905.2       // for US

// LoRa bandwidth. Keep the decimal point to designate float.
// Allowed values are 7.8, 10.4, 15.6, 20.8, 31.25, 41.7, 62.5, 125.0, 250.0 and 500.0 kHz.
#define BANDWIDTH 31.25

// Number from 5 to 12. Higher means slower but higher "processor gain",
// meaning (in nutshell) longer range and more robust against interference.
#define SPREADING_FACTOR 7

// Transmit power in dBm. 0 dBm = 1 mW, enough for tabletop-testing. This value can be
// set anywhere between -9 dBm (0.125 mW) to 22 dBm (158 mW). Note that the maximum ERP
// (which is what your antenna maximally radiates) on the EU ISM band is 25 mW, and that
// transmissting without an antenna can damage your hardware.
#define TRANSMIT_POWER 20

volatile bool rxFlag = false;
long counter = 0;
uint64_t last_tx = 0;
uint64_t tx_time;
uint64_t minimum_pause;

WiFiManager wm;

AdafruitIO_Feed *v1F = io.feed("v1");
AdafruitIO_Feed *v2F = io.feed("v2");
AdafruitIO_Feed *v3F = io.feed("v3");
AdafruitIO_Feed *c1F = io.feed("c1");
AdafruitIO_Feed *c2F = io.feed("c2");
AdafruitIO_Feed *c3F = io.feed("c3");
AdafruitIO_Feed *Tempreature = io.feed("tempreature");
AdafruitIO_Feed *Safe = io.feed("safe");
AdafruitIO_Feed *rssisF = io.feed("rssis");
AdafruitIO_Feed *rssigF = io.feed("rssig");
AdafruitIO_Feed *commandFeed = io.feed("command");

float v1;           // volts sensor #1
float c1;           // curent ma on sensor #1
float v2;           //  volts sensor #2
float c2;           // curent ma on sensor #2
float v3;           //  volts sensor #3
float c3;           // curent ma on sensor #3
float rssis;        // this the rssi from the sat
float rssig;        // this is the rssi from the ground rx
float tempreature;  //solar panel tempreature
float lat;
float lon;
float altitude;
float rssi;
float freq_error;
int safe;
char callbuf[16];
String comment = "Heltec wifi lora32 v3 board Heltec_lora_rx_tx_V1.ino";


String WIFI_SSID;
String WIFI_PASS;

void resetWifiData() {
  Serial.println("Resetting in 3 seconds.");
  delay(1000);
  Serial.println("Resetting in 2 seconds.");
  delay(1000);
  wm.resetSettings();
  Serial.println("Resetting in 1 seconds.");
  delay(1000);
  ESP.restart();
}

void handleCommand(AdafruitIO_Data *data) {
  if (data->toInt() == 1) {  // ping
    Serial.println("send ping command  ");
    cmd_ping();
    commandFeed->save(0);
  }
  if (data->toInt() == 2) {  // cut
    Serial.println("send cut command  ");
     cmd_cut();
    commandFeed->save(0);
  }
}

// &callbuf, &v1, &c1, &v2, &c2, &v3, &c3, &tempreature, &safe, &lat, &lon, &altitude, &rssis);
void setup() {
  heltec_setup();
  Serial.println(__FILE__);
  Serial.println(" Heltec_lora_rx_tx.ino");
  Serial.println(comment);
  bool res;
  res = wm.autoConnect("PughTwiggsGS 1");  // password protected ap
  // WiFi.disconnect();
  if (!res) {
    Serial.println("Failed to connect");
    // ESP.restart();
  } else {
    //if you get here you have connected to the WiFi
    Serial.println("connected...yeey connected to wifi :)");
  }
  // delay(100);  // we are connected
  io.connect();
  int connCounter = 0;
  while (io.status() < AIO_CONNECTED) {
    Serial.print(".");
    if (connCounter > 45 * 2) {
      Serial.println("Failed to connect to Adafruit server");
      ESP.restart();
    }

    connCounter++;
    delay(500);  // we are connected
  }
  //both.println("Radio init");
  Serial.println("Radio init");
  RADIOLIB_OR_HALT(radio.begin());
  // Set the callback function for received packets
  radio.setDio1Action(rx);
  // Set radio parameters
  //both.printf("Frequency: %.2f MHz\n", FREQUENCY);
  Serial.printf("Frequency: %.2f MHz\n", FREQUENCY);
  RADIOLIB_OR_HALT(radio.setFrequency(FREQUENCY));
  Serial.printf("Bandwidth: %.1f kHz\n", BANDWIDTH);
  //both.printf("Bandwidth: %.1f kHz\n", BANDWIDTH);
  RADIOLIB_OR_HALT(radio.setBandwidth(BANDWIDTH));
  //both.printf("Spreading Factor: %i\n", SPREADING_FACTOR);
  Serial.printf("Spreading Factor: %i\n", SPREADING_FACTOR);
  RADIOLIB_OR_HALT(radio.setSpreadingFactor(SPREADING_FACTOR));
  //both.printf("TX power: %i dBm\n", TRANSMIT_POWER);
  Serial.printf("TX power: %i dBm\n", TRANSMIT_POWER);
  RADIOLIB_OR_HALT(radio.setOutputPower(TRANSMIT_POWER));
  // Start receiving
  RADIOLIB_OR_HALT(radio.startReceive(RADIOLIB_SX126X_RX_TIMEOUT_INF));
}

//  ******************************************
int i = 0;
JSONVar transmitVar;

int buttonState;

// *******************************
void loop() {

  heltec_loop();
  //display.println("hello world");
  delay(1500);
  buttonState = digitalRead(0);
  if (buttonState == 0) {
    Serial.println(buttonState);
    resetWifiData();
  }
  // if (millis() > 60 * 30 * 1000) {
  //   ESP.restart();
  // }
  io.run();
  if (io.status() < AIO_CONNECTED) {
    io.connect();
    int connCounter = 0;
    while (io.status() < AIO_CONNECTED) {
      Serial.print(".");
      if (connCounter > 15 * 2) {
        ESP.restart();
      }
      connCounter++;
      delay(500);  // we are connected
    }
  }  //


  bool tx_legal = millis() > last_tx + minimum_pause;
  //Transmit a packet every PAUSE seconds or when the button is pressed
  if ((PAUSE && tx_legal && millis() - last_tx > (PAUSE * 1000)) || button.isSingleClick()) {
    // In case of button click, tell user to wait
    if (!tx_legal) {
      both.printf("Legal limit, wait %i sec.\n", ((minimum_pause - (millis() - last_tx)) / 1000) + 1);
      return;
    }
    //both.printf("TX [%s] ", String(counter).c_str());
    Serial.printf("TX [%s] ", String(counter).c_str());
    radio.clearDio1Action();
    heltec_led(50);  // 50% brightness is plenty for this LED
    tx_time = millis();
    // RADIOLIB(radio.transmit(String(counter++).c_str()));
    i++;
    transmitVar["call"] = "w5ul";
    transmitVar["ident"] = "nick";
    transmitVar["rxd2"] = i;
    transmitVar["rxd3"] = counter++;
    transmitVar["rxd4"] = i;
    transmitVar["rssi"] = millis();
    transmitVar["snr"] = 123.124;
    String jsonString = JSON.stringify(transmitVar);
    // delay(100);
    RADIOLIB(radio.transmit(jsonString.c_str()));
    tx_time = millis() - tx_time;
    heltec_led(0);
    if (_radiolib_status == RADIOLIB_ERR_NONE) {
      both.printf("OK (%i ms)\n", tx_time);
    } else {
      both.printf("fail (%i)\n", _radiolib_status);
    }
    // Maximum 1% duty cycle
    minimum_pause = tx_time * 100;
    last_tx = millis();
    radio.setDio1Action(rx);
    RADIOLIB_OR_HALT(radio.startReceive(RADIOLIB_SX126X_RX_TIMEOUT_INF));
  }
  // float float1;
  // float float2;
  // If a packet was received, display it and the RSSI and SNR
  if (rxFlag) {
    rxFlag = false;
    byte byteArr[255];
    int numBytes = radio.getPacketLength();
    int state = radio.readData(byteArr, numBytes);
    Serial.print("numbytes:");
    Serial.println(numBytes);

    String rxdata = String((char *)byteArr);
    rxdata = rxdata.substring(0, numBytes);
    rx_parse(rxdata);
    //{"call":"w5ul","ident":"nick","rxd2":1,"rxd3":0,"rxd4":1,"rssi":2038,"snr":123.124}

    if (_radiolib_status == RADIOLIB_ERR_NONE) {
      Serial.println(rxdata);
      // sscanf(
      //   rxdata.c_str(),
      //   "%f,%f",
      //   &float1,
      //   &float2
      //   );
      //both.printf("  RSSI: %.2f dBm\n", radio.getRSSI());
      Serial.printf("  RSSI: %.2f dBm\n", radio.getRSSI());
      //both.printf("  SNR: %.2f dB\n", radio.getSNR());
      Serial.printf("  SNR: %.2f dB\n", radio.getSNR());

      // delay(1000);
      JSONVar myObject = JSON.parse(rxdata.c_str());
      // Serial.println(JSON.typeof(myObject));

      if (JSON.typeof(myObject) != "undefined" && myObject.hasOwnProperty("rssi")) {
        Serial.print("myObject[\"rssi\"] = ");

        // Serial.println(JSON.typeof(myObject["rssi"]));
        Serial.println(myObject["rssi"]);
        //adafruitio.send(myObject["rssi"]);
      }
    }
    RADIOLIB_OR_HALT(radio.startReceive(RADIOLIB_SX126X_RX_TIMEOUT_INF));
  }
}

//   ***********Can't do Serial or display things here, takes too much time for the interrupt
void rx() {
  rxFlag = true;
}
// ************************************************
void rx_parse(String rxdata) {
  rssig = radio.getRSSI();
  freq_error = radio.getFrequencyError();

  sscanf(rxdata.c_str(), "%s ,%f ,%f ,%f ,%f ,%f ,%f ,%f ,%d ,%f ,%f ,%f ,%f ", &callbuf, &v1, &c1, &v2, &c2, &v3, &c3, &tempreature, &safe, &lat, &lon, &altitude, &rssis);
  Serial.print("call ");
  Serial.println(callbuf);
  Serial.print("v1 is ");
  Serial.print(v1);
  Serial.print(" c1 is ");
  Serial.print(c1);
  Serial.print(" p1 is ");
  Serial.println(v1 * c1);
  Serial.print("v2 is ");
  Serial.print(v2);
  Serial.print(" c2 is ");
  Serial.print(c2);
  Serial.print(" p2 is ");
  Serial.println(v2 * c2);
  Serial.print("v3 is ");
  Serial.print(v3);
  Serial.print(" c3 is ");
  Serial.print(c3);
  Serial.print(" p3 is ");
  Serial.print(v3 * c3);
  Serial.print("     p1 -p2 -p3 is ");
  Serial.println((v1 * c1) - (v2 * c2) - (v3 * c3));
  Serial.print("Tempreature  is:   ");
  Serial.println(tempreature);
  Serial.print("State of the sat  is:   ");
  Serial.println(safe);
  Serial.print("Lat is:   ");
  Serial.println(lat, 6);
  Serial.print("Lon is:   ");
  Serial.println(lon, 6);
  Serial.print("Altitude in meters is: ");
  Serial.println(altitude);
   Serial.print("rssig  is:   ");  // orignal fron the ground tx to the sat
   Serial.println(radio.getRSSI());
   Serial.print("rssis  is:   ");  // siginal from the satellite observed on ground rx
  Serial.println(rssis);
  Serial.print("The freq is ");
  Serial.println(FREQUENCY);
  Serial.print("The frequency_error is: ");
  Serial.println(freq_error);
  Serial.println(" done  ****       -----------------        ********");
  Serial.println("&callbuf, &v1, &c1, &v2, &c2, &v3, &c3, &tempreature, &safe, &lat, &lon, &altitude, &rssis)");
  v1F->save(v1, lat, lon, altitude);
  v2F->save(v2, c2,altitude);
  v3F->save(v3,c3,tempreature,safe);
  c1F->save(c1,rssig,rssis);
  c2F->save(c2);
  c3F->save(c3, tempreature, altitude);
  Tempreature->save(tempreature);
  Safe->save(safe);
  rssigF->save(radio.getRSSI());
  rssisF->save(rssis);

  display.clear();
  display.display();
  //display.setCourser(0, 0);

  display.print("V1 ");
  display.print(v1);
  display.print("  C1 ");
  display.println(c1);

  display.print("V2 ");
  display.print(v2);
  display.print("  C2 ");
  display.println(c2);

  display.print("V3 ");
  display.print(v3);
  display.print("  C3 ");
  display.println(c3);

  //display.print(0, 20, "hello");
  display.print("Lat ");
  display.print(lat, 6);
  display.print("  Lon ");
  display.println(lon, 6);
}

//   ***************************************************
void cmd_ping() {
  RADIOLIB_OR_HALT(radio.startTransmit("w5ul-11890ping"));
  Serial.println("Tx A strig  ***********  >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>");
  Serial.println("w5ul-11890ping");
}

void cmd_cut() {
  //RADIOLIB_OR_HALT(radio.startTransmit("w5ul-11890ping"));
    RADIOLIB_OR_HALT(radio.startTransmit("w5ul-11890cut"));
  Serial.println("Tx A strig  ***********  >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>");
  Serial.println("w5ul-11890cut");
}
//   Serial.println("Tx A strig  ***********  >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>");
//   Serial.println("w5ul-11890cut");
// }


//  ******************************
/*

void resetWifiData() {  87
void handleCommand(AdafruitIO_Data *data) {  98
void setup() {    112
void loop() {  167
void rx() {  275
void rx_parse(String rxdata) { 279

25 09 19
add cmd_ping saVES
Now got display with lat lon
still have a display issue
sav3-e Heltec_LoRa_rx_tx_maintance V3
25 09 21
fixed cut cmd
Heltec_LoRa_rx_tx_maintance_v3.ion
saved
25 09 23
deleted save cmd in set up saved Heltec_LoRa_rx_tx_maintance v4

*/