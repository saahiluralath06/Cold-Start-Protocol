#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_adc/adc_oneshot.h"
#include "driver/ledc.h"

static const char* tag = "balls";

class PWM
{
    private:
    float duty;
    gpio_num_t gpio;

    public: 
    void PWMinit(gpio_num_t gpio)
    {
        ledc_timer_config_t timer_conf = {};
        timer_conf.speed_mode = LEDC_LOW_SPEED_MODE;
        timer_conf.timer_num = LEDC_TIMER_0;
        timer_conf.duty_resolution = LEDC_TIMER_13_BIT; // divides 0.2ms into 8092 chunks. 
        timer_conf.freq_hz = 50;
        timer_conf.clk_cfg = LEDC_AUTO_CLK;
        


        ledc_timer_config(&timer_conf);

  

        //channel config
        ledc_channel_config_t chnl_conf = {};
        chnl_conf.gpio_num = gpio;
        chnl_conf.speed_mode = LEDC_LOW_SPEED_MODE;
        chnl_conf.channel = LEDC_CHANNEL_0;
        chnl_conf.timer_sel = LEDC_TIMER_0;
        chnl_conf.duty = 0;
        chnl_conf.hpoint = 0;
        
        //push config
        ledc_channel_config(&chnl_conf);
    }

    void setduty(float duty)
    {
        this->duty = (duty);
        float raw_duty = (1-duty)*8191;
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, (int32_t)raw_duty); // 0 degrees is 0.5 ms which is 8092/20 * 0.5
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    }

    float getduty()
    {
        return duty;
    }


};

class I2C_manager // creates a an i2c bus handle and config
{
    public: 
    i2c_master_bus_handle_t bus_handle;
    void i2c_bus_setup(gpio_num_t sda_pin, gpio_num_t scl_pin)
    {
        i2c_master_bus_config_t bus_config = {};
        bus_config.i2c_port = I2C_NUM_0;
        bus_config.sda_io_num = sda_pin;
        bus_config.scl_io_num = scl_pin;
        bus_config.clk_source = I2C_CLK_SRC_DEFAULT;
        bus_config.glitch_ignore_cnt = 7;

        i2c_new_master_bus(&bus_config, &bus_handle);
    }
    

};

class current_power
{
    private: 
    i2c_master_dev_handle_t dev_handle;

    const uint8_t current_address[1] = {0x01};
    const uint8_t power_address[1] = {0x03};
    const uint8_t vbus_address[1] = {0x02};
    const uint8_t config[3] = {0x00, 0x6C, 0xDF}; // 4.7 ms total time to get current and power, averaged over 4. 588 588.


    uint8_t raw_current[2];
    uint8_t raw_power[2];
    uint8_t raw_vbus[2];


    float current = 0;
    float power = 0;
    float vbus = 0;

    public:
    void initialise_current_sense(i2c_master_bus_handle_t bus_handle) 
    {
        i2c_device_config_t device_config = {};
        device_config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
        device_config.device_address = 0x40;
        device_config.scl_speed_hz = 400000;

        i2c_master_bus_add_device(bus_handle, &device_config, &dev_handle);

        i2c_master_transmit(dev_handle, config, sizeof(config), -1);


    }

    void read_current_power()
    {
        i2c_master_transmit_receive(dev_handle, current_address, sizeof(current_address), raw_current, sizeof(raw_current), -1);
        i2c_master_transmit_receive(dev_handle, power_address, sizeof(power_address), raw_power, sizeof(raw_power), -1);
        i2c_master_transmit_receive(dev_handle, vbus_address, sizeof(vbus_address), raw_vbus, sizeof(raw_vbus), -1);

        this->current = static_cast<int16_t>((raw_current[0] << 8 | raw_current[1]))*1.25/1000.0;
        this->power = (raw_power[0] << 8 | raw_power[1])*10/1000.0;
        this->vbus = (raw_vbus[0] << 8 | raw_vbus[1])*1.25/1000.0;
    }

    float get_current()
    {
        return this->current;
    }

    float get_power()
    {
        return this->power;
    }
};

extern "C" void app_main(void)
{
    I2C_manager manager;
    manager.i2c_bus_setup(GPIO_NUM_21, GPIO_NUM_22);
    current_power INA260;
    INA260.initialise_current_sense(manager.bus_handle);
    PWM heater_duty;
    heater_duty.PWMinit(GPIO_NUM_19);
    heater_duty.setduty(0.1);

    while(1)
    {
        INA260.read_current_power();
        float x = INA260.get_current();
        float y = INA260.get_power();

        ESP_LOGI(tag, "Current: %.2f, Power: %.2f", x, y);
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
