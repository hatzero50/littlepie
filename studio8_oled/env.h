#ifndef ENV_H
#define ENV_H
#include <stdint.h>
enum { OK_SAMPLE, NO_REPLY, TIMING, CRC_BAD, INVALID_DATA, PIN_FAULT, NEXT_PAGE, AUTO_MODE, F1_TAP, F1_LONG };
typedef struct { uint32_t kind; int temp10, rh10; } Event;
Event sensor_read(void);
void ui_receive(Event e,uint32_t lag);
typedef struct { unsigned priority,used,peak,size,overflow; } TaskView;
int task_view(unsigned index,TaskView *out);
unsigned queue_failures(void);
typedef struct {unsigned available,level,count,failed,mean,maximum,wall;} Lab;
void trace_read(unsigned char *out);
void load_set(unsigned value);
Lab lab_read(void);
#endif
