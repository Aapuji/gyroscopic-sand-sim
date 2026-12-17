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

void print_row_sand_counts(Sim *sim) {
    Serial.print("[");
    for (int j = 0; j < SIM_HEIGHT; j++) {
        Serial.print(sim->filled_cells_in_row[j]);
        Serial.print(", ");
    }
    Serial.println("]");
}

uint16_t quad_col = 0;

void fill(int x, int y, int width, int height, Material mat) {
  uint16_t col;
  switch (mat) {
    case EMPTY:
      col = BLACK;
      break;
    case SAND:
      // col = YELLOW;
      if (quad_col == 0) {
        col = RED;
      } else if (quad_col == 1) {
        col = YELLOW;
      } else {
        col = MAGENTA;
      }
      quad_col = (quad_col + 1) % 3;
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
  // morph_close(&sim);

  /*frame(&sim, DOWN, 80);
  morph_close(&sim);

  for (int y = 0; y < SIM_HEIGHT; y++) {
    Serial.print(y);
    Serial.print(": ");
    for (int x = 0; x < SIM_WIDTH; x++) {
        Serial.print(get_morph(sim.cells[y][x]) ? "1" : " ");
        Serial.print(", ");
    }
    Serial.println("");
  }

  Serial.println("Done"); */
}


float get_z_rotation_delta() {
  sensors_event_t sensor_event;
  
  gyro.getEvent(&sensor_event);

  return sensor_event.gyro.z;
}

int i = 0;

float dir = (float) DOWN;
void loop() {
  // if (i < 1) {
    int start_time = millis();
    dir -= get_z_rotation_delta();
    int quantized_dir = (int) dir % NUM_DIRS;
    frame(&sim, quantized_dir, 1);
    int num_quads = mesh_sim(&sim, fill);

    // Serial.print("Num quads: ");
    // Serial.println(num_quads);

    // Serial.print(" | Frame duration: ");
    tft.setCursor(0, 0);
    tft.fillRect(0, 0, 20, 10, BLACK);
    tft.println(millis() - start_time);
    // Serial.println(millis() - start_time);
  // }
  i++;
}
