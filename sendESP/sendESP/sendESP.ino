#include <esp_now.h>
#include <WiFi.h>
#include <string.h>

// initiate code espnow
uint8_t broadcastAddress[] = {0x08,0xF9,0xE0,0x6C,0x48,0x93}; //  MAC :ESP8266

char dataSend[2];
char dataRecive[12];

esp_now_peer_info_t peerInfo;

void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Send Success" : "Send Fail");
}

// warming
int led_red = 5;

void OnDataRecv(const esp_now_recv_info_t * esp_now_info, const uint8_t *incomingDataBytes, int len) {
  memcpy(&dataRecive, incomingDataBytes, 11);
  Serial.print("Recived data: ");
  Serial.println(dataRecive);
  if(dataRecive[0] == '1'){
    digitalWrite(led_red, HIGH);
    delay(100);
    digitalWrite(led_red, LOW);
    delay(100);    
    digitalWrite(led_red, HIGH);
    delay(100);
    digitalWrite(led_red, LOW);
  }
}
// end code espnow

// initiate code sensor
const int analogPin1 = 34;
const int analogPin2 = 35;
const int analogPin3 = 32;
const int analogPin4 = 33;
int sensor_array[4] = {0,0,0,0};
int sensor();
// end code sensor

// initiate code joyStick
int xPin =  36;
int yPin =  39;
int readJoystick();
// end code joyStick

int buttonSwitchControl =  18;
int buttonSwitchLight = 19;
// initate interupe button
volatile bool buttonPressed = false;
void IRAM_ATTR handleButtonPress() {
  buttonPressed = true;
}

volatile bool buttonLight = false;
void IRAM_ATTR handleButtonLight() {
  buttonLight = true;
}


// end interupe button

void setup() {

  Serial.begin(115200);

  // setup espnow
  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  esp_now_register_send_cb(OnDataSent);
  esp_now_register_recv_cb(OnDataRecv);

  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0; // 0 là kênh mặc định
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK){
    Serial.println("Failed to add peer");
    return;
  }
   Serial.println("Peer added");
  // end setup espnow

  // setup interupe button
  pinMode(buttonSwitchControl, INPUT_PULLUP); 
  attachInterrupt(digitalPinToInterrupt(buttonSwitchControl), handleButtonPress, FALLING);

  pinMode(buttonSwitchLight, INPUT_PULLUP); 
  attachInterrupt(digitalPinToInterrupt(buttonSwitchLight), handleButtonLight, FALLING);
  // end setup interupe button

  pinMode(led_red, OUTPUT);
  digitalWrite(led_red, LOW);

}

bool checkControl = 0;
int valueState();

char dataString[2];
void convertToString(int value);

void loop() {

  convertToString(valueState());
  Serial.println(dataString);

  strcpy(dataSend, dataString);
  esp_now_send(broadcastAddress, (uint8_t *) dataSend, strlen(dataSend));

  // send data 
  delay(10); 
}

void convertToString(int value){
  sprintf(dataString, "%d", value);
  //Serial.println(dataString);
}

unsigned long long lastTimeControl = 0;
unsigned long long lastTimelight = 0;
unsigned long long timeDelay = 1000;

int valueState(){

  int state = 0;
  
  if (buttonPressed && (millis() - lastTimeControl > timeDelay)) {
    lastTimeControl = millis();
    checkControl ^= 1;
    buttonPressed = false; 
  }
  if(!buttonLight)
  {
    if(checkControl == 0){
      state = sensor();
    }
    else{
      state = readJoystick();
    }
  }
  else if (buttonLight && (millis() - lastTimelight > timeDelay)){
    lastTimelight = millis();
    state = 5;
    buttonLight = false;
  }
 // Serial.printf("Type: %d  State: %d \n", checkControl ,state);
  return state;

}

int sensor(){
  
  sensor_array[3] = analogRead(analogPin4);
  sensor_array[2] = analogRead(analogPin3);
  sensor_array[1] = analogRead(analogPin2);
  sensor_array[0] = analogRead(analogPin1);

  for(int i=0;i<=3;i++){
    if(sensor_array[i]>500){
      sensor_array[i]=1;
    }
    else{
      sensor_array[i]=0;
    }
  }

  int sum=0;
  for(int i=0;i<=3;i++){
  sum=sum*10+sensor_array[i];
  }
  // Serial.println(" Sum :  ");
  // Serial.print(sum);
  
  int flag=0;
  if(sum==1100){
    flag=1;
    //Serial.printf("%d\n",flag);
    //Serial.printf("Xe tien\n");
   }
  else if(sum==1000){
    flag=2;
    //Serial.printf("%d\n",flag);
    //Serial.printf("Xe lui\n");
   }
  else if(sum==0000){
    flag=3;
    //Serial.printf("%d\n",flag);
    //Serial.printf("Xe re trai\n");
   }
  else if(sum==0001){
    flag=4;
    //erial.printf("%d\n",flag);
    //Serial.printf("Xe re phai\n");
   }
  else{
    flag=0;
    //Serial.printf("%d\n",flag);
    //Serial.printf("xe dung yen\n");
   }

  return flag;
}

int readJoystick() {
  int flag = 0;
  int xVal = analogRead(xPin);      // Đọc trục X
  int yVal = analogRead(yPin);      // Đọc trục Y
  Serial.printf(" X: %d  Y: %d \n", xVal, yVal);
  // Xác định hướng
  if (yVal < 4000 && yVal >= 100 && xVal < 300) {
    flag = 3;  // Trái
  } else if (yVal < 4000 && yVal >= 100 && xVal > 4000 ) {
    flag = 4;  // Phải
  } else if (xVal < 4100 && xVal >= 0 && yVal < 500) {
    flag = 1;  // Lên
  } else if (xVal < 4100 && xVal >= 0 && yVal > 3900) {
    flag = 2;  // Xuống
  } else {
    flag = 0;  // Không di chuyển
  }

  // In giá trị trạng thái                                                                                                                                        
  return flag;
  
}