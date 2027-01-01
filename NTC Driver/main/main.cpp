#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_adc/adc_oneshot.h"
#include <math.h>

static const char* tag = "NTC_SENSOR";

class NTC
{
    private:
    float vcc;
    float r_fixed;
    gpio_num_t pin; 
    
    // NTC Characteristics
    float beta = 3950.0;         
    float r_nominal = 10000.0;   
    float t_nominal = 298.15;    

    int raw_vgpio = 0;
    float vgpio = 0;

    // Dynamic ADC mapping variables
    adc_unit_t adc_unit;
    adc_channel_t adc_channel;
    adc_oneshot_unit_handle_t adc_handle;
    
    public:
    void init(gpio_num_t gpio, float r_fixed, float vcc)
    {
        this->pin = gpio;
        this->r_fixed = r_fixed;
        this->vcc = vcc;

        // Automatically resolve ADC Unit and Channel from the provided GPIO pin
        esp_err_t err = adc_oneshot_io_to_channel(gpio, &adc_unit, &adc_channel);
        if (err != ESP_OK) {
            ESP_LOGE(tag, "Invalid ADC pin provided!");
            return;
        }

        adc_oneshot_unit_init_cfg_t init_conf_x = {};
        init_conf_x.unit_id = adc_unit;
        adc_oneshot_new_unit(&init_conf_x, &adc_handle);

        adc_oneshot_chan_cfg_t chnl_conf = {};
        chnl_conf.bitwidth = ADC_BITWIDTH_DEFAULT;
        // Standard attenuation for up to ~3.1V readings
        chnl_conf.atten = ADC_ATTEN_DB_12; 

        adc_oneshot_config_channel(adc_handle, adc_channel, &chnl_conf);
    }

    float calculate_temp()
    {
        // Read directly from the dynamically assigned channel
        adc_oneshot_read(adc_handle, adc_channel, &raw_vgpio);
        
        vgpio = (3.3 / 4095.0) * raw_vgpio; 
        
        // Prevent division by zero mathematically crashing the ESP32
        if (vgpio <= 0.01) return -273.15; 
        if (vgpio >= vcc - 0.01) return 999.0; // Open circuit error value

        // Assuming divider topology: VCC -> R_fixed -> (ADC Pin) -> NTC -> GND
        float r_ntc = r_fixed * (vgpio / (vcc - vgpio));
        
        // Steinhart-Hart Equation
        float temp_kelvin = 1.0 / (1.0 / t_nominal + (1.0 / beta) * log(r_ntc / r_nominal));
        float temp_celsius = temp_kelvin - 273.15;
        
        return temp_celsius;
    }
};

extern "C" void app_main(void)
{
    NTC my_thermistor;
    
    // Automatically maps GPIO_NUM_26 to its correct ADC unit and channel (ADC2_CH9)
    my_thermistor.init(GPIO_NUM_26, 10000.0, 3.3);

    while (true)
    {
        float temp = my_thermistor.calculate_temp();
        
        if (temp > -273.0 && temp < 999.0) 
        {
            ESP_LOGI(tag, "Current Temperature: %.2f C", temp);
        }
        else 
        {
            ESP_LOGE(tag, "Sensor wiring error or disconnected!");
        }
        
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}