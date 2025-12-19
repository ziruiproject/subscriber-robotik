#include <Arduino.h>
#include <LiquidCrystal_I2C.h> // Header tetap sama
#include <micro_ros_platformio.h>

#include <rcl/rcl.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>
#include <std_msgs/msg/string.h>

// Inisialisasi: Alamat, Kolom, Baris, Pin SDA, Pin SCL
// Sesuaikan pin 21 & 22 dengan koneksi fisik Anda
LiquidCrystal_I2C lcd(0x27, 16, 2); 

rcl_subscription_t subscriber;
std_msgs__msg__String msg;
rclc_executor_t executor;
rclc_support_t support;
rcl_allocator_t allocator;
rcl_node_t node;

#define RCCHECK(fn) { rcl_ret_t temp_rc = fn; if((temp_rc != RCL_RET_OK)){error_loop();}}
#define RCSOFTCHECK(fn) { rcl_ret_t temp_rc = fn; if((temp_rc != RCL_RET_OK)){}}

void error_loop() {
  while(1) { delay(100); }
}

void subscription_callback(const void * msvin) {
  const std_msgs__msg__String * msg = (const std_msgs__msg__String *)msvin;
  
  // Update LCD Baris ke-2
  lcd.setCursor(0, 1);
  lcd.print("                "); // Clear line
  lcd.setCursor(0, 1);
  lcd.print(msg->data.data); 
}

void setup() {
  // Setup LCD khusus library iakop
  // Jika tidak menggunakan pin default, gunakan: lcd.begin(SDA_PIN, SCL_PIN);
  lcd.begin(); 
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Shape Detection:");

  Serial.begin(115200);
  set_microros_serial_transports(Serial);
  
  allocator = rcl_get_default_allocator();
  RCCHECK(rclc_support_init(&support, 0, NULL, &allocator));
  RCCHECK(rclc_node_init_default(&node, "esp32_lcd_node", "", &support));

  RCCHECK(rclc_subscription_init_default(
    &subscriber,
    &node,
    ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, String),
    "yudha_chatter"));

  // Alokasi Buffer String
  static char buffer[50];
  msg.data.data = buffer;
  msg.data.capacity = 50;

  RCCHECK(rclc_executor_init(&executor, &support.context, 1, &allocator));
  RCCHECK(rclc_executor_add_subscription(&executor, &subscriber, &msg, &subscription_callback, ON_NEW_DATA));
}

void loop() {
  RCSOFTCHECK(rclc_executor_spin_some(&executor, RCL_MS_TO_NS(100)));
  delay(10);
}