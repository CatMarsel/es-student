#pragma once
#include <stdint.h>
#include <stdbool.h>
typedef void (*block_task_callback_t)(const uint16_t *,uint32_t,uint32_t);
bool block_task_start(uint32_t count,block_task_callback_t on_block);
void block_task_handle(void);
