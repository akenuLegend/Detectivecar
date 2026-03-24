#include <ESP8266WiFi.h>
#include <espnow.h>
#include <SoftwareSerial.h>

SoftwareSerial mySerial(2, 14);

uint8_t broadcastAddress[] = {0x3C,0x8A,0x1F,0xA7,0x8D,0x40}; // Thay thế bằng MAC của ESP32

char dataRecive[2];
char dataSend[12];

void OnDataSent(uint8_t *mac_addr, uint8_t sendStatus) {
  if (sendStatus == 0){
    Serial.println("Send success");
  }
  else{
    Serial.println("Send fail");
  }
}

void OnDataRecv(uint8_t * mac, uint8_t *incomingDataBytes, uint8_t len) {
  memcpy(&dataRecive, incomingDataBytes, 1);

}

unsigned long long lastTimelight = 0;
unsigned long long timeDelay = 500;
bool check_light = 0;
int led = 15;

void setup() {

  Serial.begin(115200);
  mySerial.begin(9600);

  WiFi.mode(WIFI_STA);

  if (esp_now_init() != 0) { // 0 là mã thành công trên ESP8266
    Serial.println("Error initializing ESP-NOW");
    //return;
  }

  esp_now_set_self_role(ESP_NOW_ROLE_COMBO);

  esp_now_register_send_cb(OnDataSent);
  esp_now_register_recv_cb(OnDataRecv);

  esp_now_add_peer(broadcastAddress, ESP_NOW_ROLE_COMBO, 0, NULL, 0);
  Serial.println("Peer added");

  pinMode(led, OUTPUT);
  digitalWrite(led, LOW);

}

char dataString[3];
//void convertToString(float value);

void loop() {

  sendDataToStm32();
  receiveDataFromStm32();

  strcpy(dataSend, dataString);
  esp_now_send(broadcastAddress, (uint8_t *) &dataSend, sizeof(dataSend));

  delay(10); 
}

void sendDataToStm32(){
  if(dataRecive[0] == '5' && (millis() - lastTimelight > timeDelay) ){
    check_light ^= 1;
    if(check_light == 1){
      digitalWrite(led, HIGH);
    }
    else{
      digitalWrite(led, LOW);
    }
  
  }

  mySerial.println(dataRecive);
  Serial.printf("data send to stm32: %s ", dataRecive);
}

void receiveDataFromStm32(){
  if (mySerial.available()) { 
    String data = mySerial.readString();
    dataString[0] = data[0];
  }
  else{
    dataString[0] = '9';
  }
  Serial.print("Data from stm32: ");
  Serial.println(dataString);
}


