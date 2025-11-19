#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_timer.h"
#include "stdio.h"
#include "driver/gpio.h"

// Semaphore for taskA
SemaphoreHandle_t semTaskA;

#define USER_BUTTON_PIN 34    // Example: User button GPIO
#define LED_C_PIN 22          // Third LED for taskC

// Mode flag: 1 = Mode1, 2 = Mode2
volatile int systemMode = 1;

// Busy wait function to simulate execution time
void busyWork(uint32_t duration_ms) {
    uint64_t start_time = esp_timer_get_time();                  // Get current time in microseconds
    uint64_t end_time = start_time + duration_ms * 1000ULL;      // Compute end time in µs
    while (esp_timer_get_time() < end_time) {
        __asm__ __volatile__("NOP"); // Do nothing, just occupy CPU
    }
}

// High-priority control task for releasing taskA
void taskACtrl(void *pvParameters) {
    while (1) {
        if(systemMode != 1) {
            vTaskDelete(NULL);
        }
        printf("%lld,taskACtrl,start\n", esp_timer_get_time());
        // Give semaphore to taskA
        xSemaphoreGive(semTaskA);
        busyWork(50); // Simulate brief execution
        printf("%lld,taskACtrl,end\n", esp_timer_get_time());
        vTaskDelay(pdMS_TO_TICKS(3000)); // Period = 3000 ms
    }
}

// Lower-priority taskA, released by taskACtrl
void taskA(void *pvParameters) {
    while (1) {
        if(systemMode != 1) {
            vTaskDelete(NULL);
        }
        xSemaphoreTake(semTaskA, portMAX_DELAY); // Wait until semaphore is given
        printf("%lld,taskA,start\n", esp_timer_get_time());
        busyWork(300); // Simulate 300 ms of execution
        printf("%lld,taskA,end\n", esp_timer_get_time());
    }
}

// Lower-priority periodic taskB
void taskB(void *pvParameters) {
    while (1) {
        if(systemMode != 1) {
            vTaskDelete(NULL);
        }
        printf("%lld,taskB,start\n", esp_timer_get_time());
        busyWork(400); // Simulate 400 ms execution
        printf("%lld,taskB,end\n", esp_timer_get_time());
        vTaskDelay(pdMS_TO_TICKS(2000)); // Period = 2000 ms
    }
}

void taskC(void *pvParameters) {
    while (1) {
        if(systemMode != 2) {
            vTaskDelete(NULL);
        }
        printf("%lld,taskC,start\n", esp_timer_get_time());
        busyWork(700);
        printf("%lld,taskC,end\n", esp_timer_get_time());
        vTaskDelay(pdMS_TO_TICKS(1500));
    }
}

void IRAM_ATTR userButtonISR(void* arg) {                   // Interrupt Service Routine for user button
    systemMode = (systemMode == 1) ? 2 : 1; // toggle between modes
}

// Main application
void app_main(void) {
    // Create the binary semaphore for taskA
    semTaskA = xSemaphoreCreateBinary();

    // Configure user button as input with ISR
    gpio_config_t btn_conf = {
        .pin_bit_mask = 1ULL << USER_BUTTON_PIN,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .intr_type = GPIO_INTR_NEGEDGE
    };
    gpio_config(&btn_conf);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(USER_BUTTON_PIN, userButtonISR, NULL);

    // Create tasks with priorities (higher number = higher priority)
    xTaskCreate(taskACtrl, "taskACtrl", 1024, NULL, 3, NULL); // High priority
    xTaskCreate(taskA, "taskA", 1024, NULL, 1, NULL);         // Low priority
    xTaskCreate(taskB, "taskB", 1024, NULL, 2, NULL);         // Medium priority

    while (1) {
        if (systemMode == 2) {
            // Ensure Mode1 tasks are deleted (handled inside tasks themselves)
            // Create taskC if not already running
            static TaskHandle_t taskCHandle = NULL;
            if (taskCHandle == NULL) {
                xTaskCreate(taskC, "taskC", 1024, NULL, 2, &taskCHandle);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(100)); // Check mode periodically
    }
}
