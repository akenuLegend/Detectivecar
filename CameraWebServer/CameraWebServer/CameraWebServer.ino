#include "esp_camera.h"
#include <WiFi.h>

#define CAMERA_MODEL_AI_THINKER
#include "camera_pins.h"

// WiFi credentials
const char *ssid = "@@"; // Thay bằng SSID của bạn
const char *password = "12345888"; // Thay bằng mật khẩu WiFi

// LED pin for status (GPIO 14)
uint8_t led = 14;

void startCameraServer();
void setupLedFlash(int pin);

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Serial.println();

  // Initialize LED pin and turn off
  pinMode(led, OUTPUT);
  digitalWrite(led, LOW);

  // Camera configuration
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000; // 20MHz for stability (try 40000000 if stable)
  config.frame_size = FRAMESIZE_VGA; // 
  config.pixel_format = PIXFORMAT_JPEG; // For streaming
  config.grab_mode = CAMERA_GRAB_LATEST;
  config.fb_location = CAMERA_FB_IN_PSRAM;
  config.jpeg_quality = 40; // High quality (lower number = better quality)
  config.fb_count = 2; // Double buffer for smooth streaming

  // Check PSRAM
  if (psramFound()) {
    Serial.println("PSRAM found and enabled");
  } else {
    Serial.println("PSRAM not found, switching to DRAM");
    config.fb_location = CAMERA_FB_IN_DRAM;
    config.frame_size = FRAMESIZE_VGA; // Fallback to 800x600
    config.fb_count = 1;
  }

  // Reset camera
  if (PWDN_GPIO_NUM >= 0) {
    pinMode(PWDN_GPIO_NUM, OUTPUT);
    digitalWrite(PWDN_GPIO_NUM, HIGH);
    delay(10);
    digitalWrite(PWDN_GPIO_NUM, LOW);
    delay(10);
  }
  if (RESET_GPIO_NUM >= 0) {
    pinMode(RESET_GPIO_NUM, OUTPUT);
    digitalWrite(RESET_GPIO_NUM, LOW);
    delay(10);
    digitalWrite(RESET_GPIO_NUM, HIGH);
    delay(10);
  }

  // Wait for power stabilization
  Serial.println("Waiting for power stabilization...");
  delay(5000);

   // Log configured XCLK
  Serial.printf("Configured XCLK frequency: %d Hz\n", config.xclk_freq_hz);-

  // Initialize camera
  Serial.println("Starting camera init...");
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x\n", err);
    digitalWrite(led, HIGH); // Turn on LED to indicate error
    return;
  }
  Serial.println("Camera initialized successfully");

  // Configure sensor
  sensor_t *s = esp_camera_sensor_get();
  if (s->id.PID == OV2640_PID) { // OV2640, not OV3660
    s->set_brightness(s, 0); // Increase brightness
    s->set_saturation(s, 1); // Adjust saturation
    s->set_raw_gma(s, 0);
  }
  s->set_framesize(s, FRAMESIZE_VGA); // Ensure frame size

  // Setup LED Flash (if defined)
  #if defined(LED_GPIO_NUM)
    setupLedFlash(LED_GPIO_NUM);
  #endif

  // Connect to WiFi
  WiFi.begin(ssid, password);
  WiFi.setSleep(false);
  Serial.print("WiFi connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");

  // Blink LED to indicate WiFi connected
  for (int i = 0; i < 3; i++) {
    digitalWrite(led, HIGH);
    delay(500);
    digitalWrite(led, LOW);
    delay(500);
  }

  // Start camera server
  startCameraServer();
  Serial.print("Camera Ready! Use 'http://");
  Serial.print(WiFi.localIP());
  Serial.println("' to connect");
}

void loop() {
  delay(10000); // Do nothing, web server handles streaming
}