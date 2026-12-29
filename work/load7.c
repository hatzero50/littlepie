#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <stddef.h>
#include "../studio7_oled/env.h"
typedef uint32_t hi_u32;
typedef void hi_void;
static unsigned now;
static uint32_t hi_get_milli_seconds(void){return now;}
#define hi_task_lock() ((void)0)
#define hi_task_unlock() ((void)0)
static void service(void);
static unsigned pr=22;
static unsigned hi_task_get_current_id(void){return 7;}
static unsigned hi_task_set_priority(unsigned id,unsigned v){assert(id==7);pr=v;return 0;}
static unsigned hi_task_get_priority(unsigned id,unsigned *v){assert(id==7);*v=pr;return 0;}
#define hi_sleep(n) do{if((n)==10){now+=10;service();}else return NULL;}while(0)
unsigned hi_msg_queue_send(unsigned,void*,unsigned,unsigned);
unsigned hi_msg_queue_wait(unsigned,void*,unsigned,unsigned*);
#include "runtime7.inc"
static Probe q[8];static unsigned rd,wr;
unsigned hi_msg_queue_send(unsigned id,void *p,unsigned t,unsigned n){
    assert(n==sizeof(Probe)&&!t);if(wr-rd==8)return 1;q[wr++%8]=*(Probe*)p;return 0;
}
unsigned hi_msg_queue_wait(unsigned id,void *p,unsigned t,unsigned *n){
    assert(*n==sizeof(Probe)&&!t);if(wr==rd)return 1;*(Probe*)p=q[rd++%8];return 0;
}
int main(void){
    available=1;now=UINT32_MAX-1000;
    for(unsigned i=1;i<=3;i++){
        load_set(i);load_task(NULL);now+=20;service();
        Lab s=lab_read();assert(s.mean==20 && s.count==(i==1?1:4));
        assert(s.failed==(i==3?4:0));
    }
    Probe old={generation,now};load_set(1);
    hi_msg_queue_send(0,&old,0,sizeof old);service();assert(!delivered);
    now+=30000;service();assert(!level);
    pulse(0);pulse(2);unsigned char tr[30];trace_read(tr);assert(tr[29]==5);
    now+=250;pulse(1);trace_read(tr);assert(tr[28]==5 && tr[29]==2);
    for(unsigned k=3;k<=6;k++){
        load_set(k);
        assert(pr==(k==5?19:22));
        for(int t=0;t<100;t++){
            load_task(NULL);
            for(int j=0;j<(k==6?2:4);j++){now+=10;service();}
        }
        assert(attempts==1200 && rejected==(k==6?0:400) && delivered+rejected==attempts);
    }
    load_set(5);assert(pr==19);now+=30000;service();assert(pr==22 && !level);
    puts("PASS three levels, overflow, stale generation, timeout across rollover, activity");
}

