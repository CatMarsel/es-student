#include "profiling.h"
#include "pico/time.h"

// 2 us per iteration: about 500000 per second, approximately 2^18 for faster recovery.
// Keep fractional microseconds in units of 1/256 us.
#define AVG_SHIFT 18
#define FRACTION_SHIFT 8
static uint32_t previous_us = 0;
static uint32_t max_us = 0;
static uint64_t avg_sum = 0;

void profiling_init(void) { previous_us = time_us_32(); }
void profiling_iteration(void)
{
    uint32_t now_us = time_us_32();
    uint32_t iteration_us = now_us - previous_us;
    previous_us = now_us;
    if (iteration_us > max_us) max_us = iteration_us;
    avg_sum = avg_sum - (avg_sum >> AVG_SHIFT) + ((uint64_t)iteration_us << FRACTION_SHIFT);
}
float profiling_avg_us(void)
{
    return (float)(avg_sum >> AVG_SHIFT) / (1 << FRACTION_SHIFT);
}
uint32_t profiling_max_us(void) { return max_us; }
void profiling_reset_max(void) { max_us = 0; }
