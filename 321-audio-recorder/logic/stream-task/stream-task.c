#include "stream-task/stream-task.h"
#include "platform/platform.h"
static stream_task_callback_t callback;
static stream_state_t state;
static uint8_t bits;
static uint32_t frames,samples;
void stream_task_init(stream_task_callback_t on_frame){callback=on_frame;state=STREAM_STATE_IDLE;}
bool stream_task_start(uint8_t b){if(state==STREAM_STATE_RUN||!platform_stream_start(b))return false;bits=b;frames=samples=0;state=STREAM_STATE_RUN;return true;}
void stream_task_stop(void){if(state==STREAM_STATE_RUN)platform_stream_stop();state=STREAM_STATE_IDLE;}
stream_state_t stream_task_get_state(void){return state;}
uint8_t stream_task_get_bits(void){return bits;}
uint32_t stream_task_get_frames(void){return frames;}
uint32_t stream_task_get_samples(void){return samples;}
uint32_t stream_task_get_overruns(void){return platform_stream_overruns();}
void stream_task_handle(void){uint32_t n;if(state!=STREAM_STATE_RUN)return;const uint8_t *data=platform_stream_next(&n);if(!data)return;stream_header_t h={STREAM_SYNC_WORD,(uint16_t)frames,(uint16_t)n};callback(&h,data,n*bits/8);frames++;samples+=n;platform_stream_release();}
