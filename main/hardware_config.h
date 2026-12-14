#pragma once

#include "driver/gpio.h"

// Пины оборудования
#define BUTTON_GPIO         GPIO_NUM_33
#define LED_GPIO            GPIO_NUM_19
#define ALARM_GPIO          GPIO_NUM_4

// MAC-адреса обеих плат ESP-NOW (STA интерфейс)
#define NODE_A_MAC_ADDR     { 0xC8, 0xF0, 0x9E, 0x4D, 0x4B, 0x4C }
#define NODE_B_MAC_ADDR     { 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF }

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
