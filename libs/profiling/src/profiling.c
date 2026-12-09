#include "profiling/profiling.h"
#include "pico/time.h"
#include <stddef.h>
typedef struct {const char *name; uint64_t count,total; uint32_t start,max;} stopwatch_t;
static stopwatch_t watches[PROFILING_STOPWATCH_COUNT];
void profiling_stopwatch_init(uint32_t id,const char *name){if(id<PROFILING_STOPWATCH_COUNT) watches[id]=(stopwatch_t){.name=name};}
#if PROFILING_ENABLED
void profiling_start(uint32_t id){if(id<PROFILING_STOPWATCH_COUNT) watches[id].start=time_us_32();}
void profiling_stop(uint32_t id){if(id<PROFILING_STOPWATCH_COUNT&&watches[id].name){stopwatch_t *w=&watches[id];uint32_t d=time_us_32()-w->start;w->count++;w->total+=d;if(d>w->max)w->max=d;}}
#endif
bool profiling_get(uint32_t id,profiling_result_t *result){if(!result||id>=PROFILING_STOPWATCH_COUNT||!watches[id].name)return false;stopwatch_t *w=&watches[id];*result=(profiling_result_t){w->name,w->count,w->count?(double)w->total/w->count:0,w->max};return true;}
void profiling_reset(void){for(uint32_t i=0;i<PROFILING_STOPWATCH_COUNT;i++){watches[i].count=0;watches[i].total=0;watches[i].max=0;}}
