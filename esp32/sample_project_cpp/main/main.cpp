#include <cstdio>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/spi_slave.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include <string>
#include <cmath>
#include <cstring>
#include "ads_b_message.h"
#include "aircraft_tracker.h"

static const char *TAG = "SPI";

void vParsingTask(void *pvParameters);
void vSPITask(void *pvParameters); 
void initSPIAndInterrupts();

constexpr gpio_num_t SPI_MISO_PIN = GPIO_NUM_19;
constexpr gpio_num_t SPI_MOSI_PIN = GPIO_NUM_23;
constexpr gpio_num_t SPI_SCK_PIN = GPIO_NUM_18;
constexpr gpio_num_t SPI_CS_PIN = GPIO_NUM_5;

constexpr size_t ADS_B_MESSAGE_LENGTH = 14;

static TaskHandle_t spi_task_handle = nullptr;

QueueHandle_t spi_queue = nullptr;

// Example 8d461f9b69a9936aef8f984e1b9a

extern "C" void app_main(void)
{
    initSPIAndInterrupts();

    spi_queue = xQueueCreate(32, sizeof(uint8_t[14]));

    xTaskCreatePinnedToCore(
        vParsingTask,
        "Parsing_Task",
        8192,
        nullptr,
        1,
        NULL,
        1
    );
    xTaskCreatePinnedToCore(
        vSPITask,       // 1. Osoitin taskin funktioon (nimi)
        "SPI_Task",     // 2. Debug-nimi taskille
        4096,           // 3. Pinon koko tavuina
        nullptr,        // 4. Taskille välitettävä parametri
        5,              // 5. Prioriteetti
        &spi_task_handle,// 6. Taskin kahva
        1               // 7. Ydin-affiniteetti
    );

}

void vParsingTask(void *pvParameters) {

    // Example 8d461f9b69a9936aef8f984e1b9a
    AircraftTracker tracker;
    uint8_t rx_buffer[14] = {0};
    while(true)
    {
        if(xQueueReceive(spi_queue, &rx_buffer, pdMS_TO_TICKS(1000)) == pdTRUE)
        {
            // Process the received SPI message
            ADS_B_Message message(rx_buffer);
            tracker.addOrUpdateAircraft(message);
        } else {
            tracker.deleteInActiveAircraft(); 
        } 
    }
}

void vSPITask(void *pvParameters) {


    alignas(4) uint8_t rx_buffer[16] = {0}; 

    spi_slave_transaction_t transmit = {};

    transmit.length = sizeof(rx_buffer) * 8; 
    transmit.rx_buffer = rx_buffer;
    transmit.tx_buffer = nullptr;

    while(true)
    {
        std::memset(rx_buffer, 0, sizeof(rx_buffer));

        esp_err_t ret = spi_slave_transmit(SPI3_HOST, &transmit, portMAX_DELAY);

        if(ret == ESP_OK)
        {
           ESP_LOGI(TAG, "Viesti vastaanotettu: %02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X",
                     rx_buffer[0], rx_buffer[1], rx_buffer[2], rx_buffer[3],
                     rx_buffer[4], rx_buffer[5], rx_buffer[6], rx_buffer[7],
                     rx_buffer[8], rx_buffer[9], rx_buffer[10], rx_buffer[11],
                     rx_buffer[12], rx_buffer[13]);

            xQueueSend(spi_queue, rx_buffer, portMAX_DELAY);
            
        } else {
            ESP_LOGE(TAG, "SPI ERROR: %s", esp_err_to_name(ret));
        }
    }
}

void initSPIAndInterrupts()
{

    spi_bus_config_t buscfg = {};
    buscfg.miso_io_num = SPI_MISO_PIN;
    buscfg.mosi_io_num = SPI_MOSI_PIN;
    buscfg.sclk_io_num = SPI_SCK_PIN;
    buscfg.quadwp_io_num = -1; 
    buscfg.quadhd_io_num = -1; 
    buscfg.max_transfer_sz = 64; 

    ESP_ERROR_CHECK(spi_bus_initialize(SPI3_HOST, &buscfg, SPI_DMA_DISABLED));

    spi_slave_interface_config_t devcfg = {};
    devcfg.mode = 0; 
    devcfg.spics_io_num = SPI_CS_PIN;
    devcfg.queue_size = 4;
    devcfg.flags = 0;
    devcfg.post_setup_cb = nullptr;
    devcfg.post_trans_cb = nullptr;

    gpio_set_pull_mode(SPI_SCK_PIN, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(SPI_CS_PIN, GPIO_PULLUP_ONLY);

    // Add the device to the SPI bus
    ESP_ERROR_CHECK(spi_slave_initialize(SPI3_HOST, &buscfg, &devcfg, SPI_DMA_DISABLED));
}
