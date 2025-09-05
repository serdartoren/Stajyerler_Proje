#include "buton_oyunu.h"

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_log.h"

#define LED_NUM    18
#define SPI_MOSI   23
#define SPI_CLK    22
#define BUTTON_PIN 15
#define BUZZER_PIN 21

static const char *TAG = "APA102_GAME";
static spi_device_handle_t spi;

static uint8_t led_buffer[(LED_NUM * 4) + 8];
static int current_led = 1;
static int direction = 1;

int target_led = LED_NUM / 2;
int level = 1;
int led_delay = 200;
int button_delay = 1;

// ---------------- 8. seviye hız dizisi ----------------
int level8_delays[] = {30, 80, 50, 100, 40, 70, 60, 90, 35, 85};
int level8_index = 0;

// ---------------- PROTOTİPLER ----------------
void apa102_init(void);
void apa102_set_pixel(int index, uint8_t r, uint8_t g, uint8_t b);
void apa102_clear(void);
void apa102_show(void);
void flash_color(uint8_t r, uint8_t g, uint8_t b, int times, int delay_ms);
void buzzer_init(void);
void buzzer_beep(int duration_ms);
void buzzer_win(void);
void buzzer_lose(void);
void show_level(int lvl);
int calculate_dynamic_delay(int base_delay, int pos, int mid);

// ---------------- APA102 ----------------
void apa102_init(void) {
    spi_bus_config_t buscfg = {
        .mosi_io_num = SPI_MOSI,
        .miso_io_num = -1,
        .sclk_io_num = SPI_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };
    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 1000000,
        .mode = 0,
        .spics_io_num = -1,
        .queue_size = 1,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI3_HOST, &buscfg, SPI_DMA_CH_AUTO));
    ESP_ERROR_CHECK(spi_bus_add_device(SPI3_HOST, &devcfg, &spi));
    memset(led_buffer, 0, sizeof(led_buffer));
    ESP_LOGI(TAG, "APA102 initialized with %d LEDs", LED_NUM);
}

void apa102_set_pixel(int index, uint8_t r, uint8_t g, uint8_t b) {
    if (index < 0 || index >= LED_NUM) return;
    int pos = 4 + index * 4;
    uint8_t brightness = 8;  // %25 parlaklık
    led_buffer[pos]     = 0xE0 | (brightness & 0x1F);
    led_buffer[pos + 1] = b;
    led_buffer[pos + 2] = g;
    led_buffer[pos + 3] = r;
}

void apa102_clear(void) {
    for (int i = 0; i < LED_NUM; i++) {
        apa102_set_pixel(i, 0, 0, 0);
    }
}

void apa102_show(void) {
    spi_transaction_t t;
    memset(&t, 0, sizeof(t));
    t.length = sizeof(led_buffer) * 8;
    t.tx_buffer = led_buffer;
    ESP_ERROR_CHECK(spi_device_polling_transmit(spi, &t));
}

// ---------------- FLASH ----------------
void flash_color(uint8_t r, uint8_t g, uint8_t b, int times, int delay_ms) {
    for (int i = 0; i < times; i++) {
        for (int j = 0; j < LED_NUM; j++) {
            apa102_set_pixel(j, r, g, b);
        }
        apa102_show();
        vTaskDelay(pdMS_TO_TICKS(delay_ms));
        apa102_clear();
        apa102_show();
        vTaskDelay(pdMS_TO_TICKS(delay_ms));
    }
}

// ---------------- BUZZER ----------------
void buzzer_init(void) {
    gpio_reset_pin(BUZZER_PIN);
    gpio_set_direction(BUZZER_PIN, GPIO_MODE_OUTPUT);
}

void buzzer_beep(int duration_ms) {
    gpio_set_level(BUZZER_PIN, 1);
    vTaskDelay(pdMS_TO_TICKS(duration_ms));
    gpio_set_level(BUZZER_PIN, 0);
    vTaskDelay(pdMS_TO_TICKS(100));
}

void buzzer_win(void) {
    for (int i = 0; i < 3; i++) buzzer_beep(200);
}

void buzzer_lose(void) {
    buzzer_beep(700);
}

// ---------------- LEVEL ----------------
void show_level(int lvl) {
    uint8_t r = 0, g = 0, b = 0;
    switch(lvl) {
        case 1: g = 64;  r = 0;   b = 0;   break;   // Yeşil
        case 2: g = 128; r = 128; b = 0;   break;   // Sarı
        case 3: g = 128; r = 255; b = 0;   break;   // Turuncu
        case 4: g = 0;   r = 255; b = 0;   break;   // Kırmızı
        case 5: g = 64;  r = 0;   b = 0;   break;   // Yeşil yanıp sön
        case 6: g = 128; r = 128; b = 0;   break;   // Sarı yanıp sön
        case 7: g = 128; r = 255; b = 0;   break;   // Turuncu yanıp sön
        case 8: r = 255; g = 0; b = 0; break;        // Kırmızı yanıp sön
        default: g = 0;  r = 255; b = 0; break;
    }
    apa102_set_pixel(0, r, g, b);
}

// ---------------- DYNAMIC DELAY ----------------
int calculate_dynamic_delay(int base_delay, int pos, int mid) {
    int distance = abs(pos - mid);
    int delay = base_delay - distance * (base_delay / 4);
    if (delay < 10) delay = 10;
    return delay;
}


// Task to be created.
void buton_oyunu( void * pvParameters )
{
    apa102_init();
    buzzer_init();

    gpio_config_t io_conf = {
        .pin_bit_mask = 1ULL << BUTTON_PIN,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = 1,
    };
    gpio_config(&io_conf);

    TickType_t last_led_tick = xTaskGetTickCount();
    TickType_t last_button_tick = xTaskGetTickCount();

    for (;;) {
        TickType_t now = xTaskGetTickCount();
        vTaskDelay(pdMS_TO_TICKS(10));   // Watchdog yememek için

        // --- Kayan LED hareketi ---
        if ((now - last_led_tick) >= pdMS_TO_TICKS(led_delay)) {

            
            current_led += direction;
            ESP_LOGI("","Konum %d",current_led);
            if (current_led >= LED_NUM - 1){
                
                ESP_LOGI("","Yon2");
                direction = -1;
            } 
            else if (current_led <= 1)
            {
                ESP_LOGI("","Yon");
            
                direction = 1;

            } 

            apa102_clear();

            int mid = target_led;
            int base_delay = led_delay;

            // 5-7. oyunlar için orta noktaya göre hız
            if(level >= 5 && level <= 7) {
                if(level == 5) base_delay = 100 ;
                else if(level == 6) base_delay = 80 ;
                else if(level == 7) base_delay = 60 ;
                led_delay = calculate_dynamic_delay(base_delay, current_led, mid);
            }

            // 8. oyun için düzensiz hız dizisi
            if(level == 8) {
                led_delay = level8_delays[level8_index];
                level8_index++;
                if(level8_index >= sizeof(level8_delays)/sizeof(level8_delays[0]))
                    level8_index = 0;
            }

            apa102_set_pixel(target_led, 128, 0, 128);   // Hedef mor
            apa102_set_pixel(current_led, 0, 255, 255);  // Kayan turkuaz
            show_level(level);
            apa102_show();

            last_led_tick = now;
        }


        // --- Buton kontrolü ---
        if (1) {
            if (gpio_get_level(BUTTON_PIN) == 0) {
                if (current_led == target_led) {
                    ESP_LOGI(TAG, "KAZANDIN! %d",current_led);
                    flash_color(0, 255, 0, 3, 50);
                    buzzer_win();

                    level++;
                    if(level > 8) {
                        level = 1;
                        led_delay = 200;
                    } else if(level >= 5 && level <= 7) {
                        led_delay = 100;
                    } else if(level == 4) led_delay = 50;
                    else if(level == 3) led_delay = 100;
                    else if(level == 2) led_delay = 150;
                } else {
                    ESP_LOGI(TAG, "KAÇIRDIN! %d -- %d",current_led,target_led);
                    flash_color(255, 0, 0, 3, 50);
                    buzzer_lose();
                    level = 1;
                    led_delay = 200;
                    level8_index = 0; // 8. seviye dizisini sıfırla
                }
            }
            last_button_tick = now;
        }
    }

}