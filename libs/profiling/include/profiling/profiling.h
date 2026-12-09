#pragma once
#include <stdint.h>
#include <stdbool.h>
#ifndef PROFILING_STOPWATCH_COUNT
#define PROFILING_STOPWATCH_COUNT 5
#endif
#ifndef PROFILING_ENABLED
#define PROFILING_ENABLED 1
#endif
typedef struct {const char *name; uint64_t count; double mean_us; uint32_t max_us;} profiling_result_t;
void profiling_stopwatch_init(uint32_t id,const char *name);
#if PROFILING_ENABLED
void profiling_start(uint32_t id);
void profiling_stop(uint32_t id);
#else
#define profiling_start(id) ((void)0)
#define profiling_stop(id) ((void)0)
#endif
bool profiling_get(uint32_t id,profiling_result_t *result);
void profiling_reset(void);
