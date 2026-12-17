#include <Adafruit_TFTLCD.h>
#include <Adafruit_GFX.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_L3GD20_U.h>

#include "sim.h"
#include "render.h"

// The control pins for the LCD can be assigned to any digital or
// analog pins...but we'll use the analog pins as this allows us to
// double up the pins with the touch screen (see the TFT paint example).
#define LCD_CS A3 // Chip Select goes to Analog 3
#define LCD_CD A2 // Command/Data goes to Analog 2
#define LCD_WR A1 // LCD Write goes to Analog 1
#define LCD_RD A0 // LCD Read goes to Analog 0

#define LCD_RESET -1 // Can alternately just connect to Arduino's reset pin

// Assign human-readable names to some common 16-bit color values:
#define	BLACK   0x0000
#define	BLUE    0x001F
#define	RED     0xF800
#define	GREEN   0x07E0
#define CYAN    0x07FF
#define MAGENTA 0xF81F
#define YELLOW  0xFFE0
#define WHITE   0xFFFF

Sim sim;
Adafruit_TFTLCD tft(LCD_CS, LCD_CD, LCD_WR, LCD_RD, LCD_RESET);
Adafruit_L3GD20_Unified gyro = Adafruit_L3GD20_Unified();

// R5G6B5 color structure
uint16_t green_increment = 0b0000000000100000;
uint16_t blue_increment = 0b0000000000000001;

void fill(int x, int y, int width, int height, Material mat) {
  uint16_t col = BLACK;
  switch (mat) {
    case EMPTY:
      break;
    case SAND:
      col = x/3 * blue_increment + y/2 * green_increment;
  }

  tft.fillRect(x * CELL_SIZE, y * CELL_SIZE, width * CELL_SIZE, height * CELL_SIZE, col);
}

void setup() {
  while (!Serial) ;
  Serial.println("Creating sim object");
  sim_create(&sim);

  put_sand_circle(&sim, SIM_WIDTH / 2, SIM_HEIGHT / 2, SIM_WIDTH / 4);
  Serial.println("Initialized simulation");

  gyro.enableAutoRange(true);
  if (!gyro.begin()) {
    Serial.println("Unable to initialize sensor...");
    while(1);
  }

  tft.reset();
  tft.begin(0x8357);
  tft.fillScreen(BLACK);
  unpause(&sim);
}


float get_z_rotation_delta() {
  sensors_event_t sensor_event;
  
  gyro.getEvent(&sensor_event);

  return sensor_event.gyro.z;
}

float dir = (float) DOWN;
float rotation_scale_factor = 1.5;

void loop() {
  int start_time = millis();
  dir -= get_z_rotation_delta() / rotation_scale_factor;
  int quantized_dir = (int) dir % NUM_DIRS;
  frame(&sim, quantized_dir, 1);
  int num_quads = mesh_sim(&sim, fill);

  tft.setCursor(0, 0);
  tft.fillRect(0, 0, 20, 10, BLACK);
  tft.println(millis() - start_time);
}
