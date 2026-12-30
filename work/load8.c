#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <stddef.h>
#include "../studio8_oled/env.h"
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
static unsigned paused,skip;
#define hi_sleep(n) do{if((n)==10){now+=10;if(skip)skip--;else if(!paused)service();}else return NULL;}while(0)
unsigned hi_msg_queue_send(unsigned,void*,unsigned,unsigned);
unsigned hi_msg_queue_wait(unsigned,void*,unsigned,unsigned*);
static unsigned hi_msg_queue_get_msg_num(unsigned);
static void publish(unsigned i,unsigned a){assert(i==3 && a);}
#include "../studio8_oled/runtime.inc"
static Probe q[8];static unsigned rd,wr;
static unsigned hi_msg_queue_get_msg_num(unsigned id){(void)id;return wr-rd;}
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
    for(unsigned k=3;k<=7;k++){
        load_set(k);
        assert(pr==(k==5?19:22));
        for(int t=0;t<100;t++){
            load_task(NULL);
            for(int j=0;j<(k>=6?2:4);j++){now+=10;if(skip)skip--;else if(!paused)service();}
        }
        assert(attempts==1200 && rejected==(k>=6?0:400) && delivered+rejected==attempts);
    }
    load_set(7);
    for(int j=0;j<8;j++){Probe p={generation,now};hi_msg_queue_send(0,&p,0,sizeof p);}
    load_task(NULL);service();service();
    assert(holds==1 && rejected==0 && delivered==20);
    /* Same two missed service slots: fixed pacing overflows; feedback waits. */
    for(unsigned k=6;k<=7;k++){
        load_set(k);skip=2;load_task(NULL);service();service();
        assert(attempts==12 && delivered+rejected==12);
        assert(k==6 ? rejected==4 : (holds==1 && !rejected));
    }
    for(unsigned k=8;k<=9;k++){
        load_set(k);
        for(unsigned j=0;j<250;j++){
            load_task(NULL);
            now+=10;service();now+=10;service();
        }
        assert(blocked>0 && attempts==3000);
        if(k==8)assert(rejected>0 && !holds);
        else assert(holds && !rejected);
    }
    load_set(7);paused=1;load_task(NULL);
    assert(holds==4 && rejected==4 && attempts==12);
    paused=0;service();service();assert(delivered==8);
    load_set(5);assert(pr==19);now+=30000;service();assert(pr==22 && !level);
    puts("PASS nine levels, delayed consumer, bounded waits, rollover, stale probes, priority restore");
}

