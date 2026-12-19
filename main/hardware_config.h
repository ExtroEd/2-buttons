#pragma once

#include "driver/gpio.h"

// Пины оборудования
#define BUTTON_GPIO         GPIO_NUM_33
#define LED_GPIO            GPIO_NUM_19
#define ALARM_GPIO          GPIO_NUM_4

// MAC-адреса обеих плат ESP-NOW (STA интерфейс)
#define NODE_A_MAC_ADDR     { 0x70, 0x4B, 0xCA, 0x17, 0x64, 0x78 }
#define NODE_B_MAC_ADDR     { 0x70, 0x4B, 0xCA, 0x16, 0xBD, 0x88 }

// Тайминги (в миллисекундах)
#define LOCK_DURATION_MS        5000U
#define ALARM_DURATION_MS       1000U
#define DEBOUNCE_DELAY_MS       20U
#define INITIAL_EVAL_DELAY_MS   30U
#define RAND_EVAL_MIN_MS        15U
#define RAND_EVAL_MAX_MS        80U

typedef struct __attribute__((packed)) {
    char command;
} struct_message_t;
