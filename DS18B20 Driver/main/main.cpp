#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_log.h"
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static const char* tag = "balls";

class temp_sense
{
    private: 
    int16_t raw_temperature = 0;
    float temperature = 0;
    bool presence = false;
    gpio_num_t data_pin;

    void init_tempsense() 
    {
        
        gpio_set_level(data_pin, 0);
        esp_rom_delay_us(482);

        taskENTER_CRITICAL(&mux);
        gpio_set_level(data_pin, 1); // leaves it floating
        esp_rom_delay_us(70);

        if(!gpio_get_level(data_pin))
        {
            presence = true;
        }

        else
        {
            presence = false;
        }
        taskEXIT_CRITICAL(&mux);

        esp_rom_delay_us(410);


    }

    void write_bit(int b) // must be atleast 60us long 
    {
        if(b == 1)
        {
            taskENTER_CRITICAL(&mux);
            gpio_set_level(data_pin, 0);
            esp_rom_delay_us(3);
            gpio_set_level(data_pin, 1); // floating
            esp_rom_delay_us(60);
            taskEXIT_CRITICAL(&mux);
        }

        if(b == 0)
        {
            taskENTER_CRITICAL(&mux);
            gpio_set_level(data_pin, 0);
            esp_rom_delay_us(63);
            gpio_set_level(data_pin, 1); // floating
            taskEXIT_CRITICAL(&mux);
        }

        esp_rom_delay_us(2); // padding before writing next bit
    }

    uint8_t read_bit() // must be atleast 60us long 
    {
        uint8_t bit_level;
        taskENTER_CRITICAL(&mux);
        gpio_set_level(data_pin, 0);
        esp_rom_delay_us(2);
        gpio_set_level(data_pin, 1); // leaves it floating
        esp_rom_delay_us(10);
        bit_level = gpio_get_level(data_pin);
        esp_rom_delay_us(50);
        taskEXIT_CRITICAL(&mux);

        esp_rom_delay_us(2);
        return bit_level;

        
    }

    void write_byte(uint8_t write_data)
    {
        for(int i = 0; i < 8; i++)
        {
            write_bit(write_data & 0x01); //sends lsb first
            write_data = write_data >> 1;
        }
    }

    uint8_t read_byte()
    {
        uint8_t read_data = 0;
        for(int i = 0; i < 8; i++)
        {
            read_data = read_data | (read_bit() << i);
        }

        return read_data;
    }

    public:
    void init_gpio(gpio_num_t gpio)
    {
        gpio_reset_pin(gpio);

        this->data_pin = gpio;
        gpio_set_direction(data_pin, GPIO_MODE_INPUT_OUTPUT_OD);

    }


    float get_temperature()
    {
        init_tempsense();

        if(presence)
        {
            write_byte(0xCC);
            write_byte(0x44);
            vTaskDelay(pdMS_TO_TICKS(750));

            init_tempsense();

            write_byte(0xCC);
            write_byte(0xBE); //read scratchpad
            uint8_t lsb = read_byte();
            uint8_t msb = read_byte();
            this->raw_temperature = (msb << 8) | lsb;
            this->temperature = this->raw_temperature*0.0625f;
            return this->temperature;
        }

        else
        {
            ESP_LOGI(tag, "Sensor not detected.");
            return -100.0;
        }

    }
};

extern "C" void app_main(void)
{
    temp_sense sensor;
    sensor.init_gpio(GPIO_NUM_23);
    while(1)
    {
        ESP_LOGI(tag, "Temperature: %.2f", sensor.get_temperature());
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    



}
