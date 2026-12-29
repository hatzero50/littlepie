#include <stdio.h>
#include "ohos_init.h"
#include <hi_task.h>
#include <hi_time.h>
#include <hi_io.h>
#include <hi_gpio.h>
#include <hi_msg.h>
#include <hi_errno.h>
#include "env.h"
#include "panel.h"

typedef struct {Event event;uint32_t sent;} Message;
static hi_u32 queue;
/* Each slot has one writer. Publish and sample under the scheduler lock. */
static hi_u32 ids[3],ready[3],failed;
static void publish(unsigned i, unsigned active)
{
    hi_u32 id=hi_task_get_current_id();
    hi_task_lock();
    ids[i]=id;ready[i]=active;
    hi_task_unlock();
}
unsigned queue_failures(void)
{
    hi_task_lock();
    unsigned value=failed;
    hi_task_unlock();
    return value;
}
int task_view(unsigned index,TaskView *out)
{
    if(index>2)return 0;
    hi_task_lock();
    hi_u32 ok=ready[index],id=ids[index];
    hi_task_unlock();
    hi_task_info info={0};
    if(!ok || hi_task_get_info(id,&info) || !info.stack_size)return 0;
    *out=(TaskView){info.priority,info.curr_used,info.peak_used,info.stack_size,info.overflow_flag};
    return 1;
}
/* Application activity: one bit per 250 ms slot per producer. */
static uint32_t epoch,slots[32];
static unsigned char flags[32];
static unsigned seq;
static void pulse(unsigned index)
{
    hi_task_lock();
    uint32_t now=hi_get_milli_seconds();
    unsigned steps=(now-epoch)/250;
    if(steps){epoch+=steps*250;seq+=steps;}
    unsigned i=seq%32;
    if(slots[i]!=seq){slots[i]=seq;flags[i]=0;}
    flags[i]|=1u<<index;
    hi_task_unlock();
}
void trace_read(unsigned char *out)
{
    hi_task_lock();
    for(unsigned k=0;k<30;k++){
        unsigned t=seq-29+k;
        out[k]=slots[t%32]==t?flags[t%32]:0;
    }
    hi_task_unlock();
}

/* Separate mailbox keeps F2 usable during overload. Only GUI consumes. */
typedef struct {uint32_t generation, sent;} Probe;
static hi_u32 mailbox;
static unsigned level,generation,rejected,available;
static unsigned delivered,delay_sum,longest;
static uint32_t opened;
static volatile unsigned mix;
static unsigned busy_after,producer,attempts,priority=22,producer_ready;
static void report_load(unsigned old,unsigned sent,unsigned lost,unsigned duration)
{
    printf("STUDIO7 END level=%u prio=%u ms=%u attempted=%u failed=%u received=%u mean=%u max=%u\n",
        old,priority,duration,sent,lost,delivered,
        delivered?delay_sum/delivered:0,longest);
}
void load_set(unsigned value)
{
    hi_task_lock();
    unsigned old=level,sent=attempts,lost=rejected,duration=hi_get_milli_seconds()-opened;
    level=0;generation++;
    unsigned ready_now=producer_ready,id=producer;
    hi_task_unlock();
    if(old)report_load(old,sent,lost,duration);
    unsigned want=value==5?19:22;
    if(want!=priority){
        hi_u32 actual=0;
        if(!ready_now || hi_task_set_priority(id,want) ||
           hi_task_get_priority(id,&actual) || actual!=want){
            printf("STUDIO7 priority unavailable\n");
            if(ready_now && !hi_task_set_priority(id,22))priority=22;
            value=0;
        }else priority=actual;
    }
    if(available){
        for(unsigned n=0;n<8;n++){
            Probe stale;hi_u32 len=sizeof stale;
            if(hi_msg_queue_wait(mailbox,&stale,0,&len))break;
        }
    }
    hi_task_lock();
    level=available?value:0;attempts=rejected=0;
    opened=hi_get_milli_seconds();
    hi_task_unlock();
    delivered=delay_sum=longest=0;
    if(level)printf("STUDIO7 BEGIN level=%u prio=%u drain=%u\n",level,priority,level==4?8u:4u);
}
static void service(void)
{
    if(!available || !level)return;
    if(hi_get_milli_seconds()-opened>=30000){load_set(0);return;}
    for(unsigned n=0;n<(level==4?8u:4u);n++){
        Probe p;hi_u32 len=sizeof p;
        if(hi_msg_queue_wait(mailbox,&p,0,&len))break;
        if(len!=sizeof p || p.generation!=generation)continue;
        unsigned ms=hi_get_milli_seconds()-p.sent;
        delivered++;delay_sum+=ms;
        if(ms>longest)longest=ms;
    }
}
Lab lab_read(void)
{
    hi_task_lock();
    Lab s={available,level,delivered,rejected,delivered?delay_sum/delivered:0,longest,busy_after};
    hi_task_unlock();
    return s;
}
static hi_void *load_task(hi_void *arg)
{
    (void)arg;
    hi_task_lock();
    producer=hi_task_get_current_id();producer_ready=1;
    hi_task_unlock();
    static const unsigned burst[]={0,1,4,12,12,12,12};
    for(;;){
        hi_task_lock();
        unsigned id=generation,v=level;
        hi_task_unlock();
        if(!v || v>6){hi_sleep(100);continue;}
        for(unsigned i=0;i<burst[v];i++){
            /* Pace the same 12 attempts over 3 sub-batches in mode 6. */
            if(v==6 && i && i%4==0){
                hi_sleep(10);
                hi_task_lock();
                unsigned changed=id!=generation;
                hi_task_unlock();
                if(changed)break;
            }
            Probe p={id,hi_get_milli_seconds()};
            unsigned failed_send=hi_msg_queue_send(mailbox,&p,0,sizeof p)!=0;
            hi_task_lock();
            if(id==generation){attempts++;rejected+=failed_send;}
            hi_task_unlock();
        }
        /* Bounded arithmetic work, no spin waiting or scheduler lock. */
        unsigned work=v>3?3:v;
        for(unsigned i=0;i<work*work*512;i++)mix=mix*1664525u+1013904223u;
        hi_sleep(v==6?20:40);
    }
    return NULL;
}

static void post(Event e)
{
    Message msg={e,hi_get_milli_seconds()};
    if (hi_msg_queue_send(queue,&msg,0,sizeof msg)) {hi_task_lock();failed++;hi_task_unlock();printf("STUDIO7 queue full\n");}
}

/* GPIO11 is exclusively F1 in this build. Never drive the DHT11 bus. */
static hi_void *f1_task(hi_void *arg)
{
    (void)arg;
    if(hi_io_set_func(HI_IO_NAME_GPIO_11,HI_IO_FUNC_GPIO_11_GPIO) ||
       hi_gpio_set_dir(HI_GPIO_IDX_11,HI_GPIO_DIR_IN) ||
       hi_io_set_pull(HI_IO_NAME_GPIO_11,HI_IO_PULL_UP)){
        printf("STUDIO7 F1 unavailable\n");
        return NULL;
    }
    publish(2,1);
    unsigned pressed=0,released=0;
    for(;;){
        hi_gpio_value v;
        pulse(2);
        if(!hi_gpio_get_input_val(HI_GPIO_IDX_11,&v)){
            if(!v){
                released=0;
                if(pressed<60)pressed++;
            }else if(pressed && ++released>=2){
                if(pressed>=2)post((Event){pressed>=50?F1_LONG:F1_TAP,0,0});
                pressed=0;released=0;
            }
        }
        hi_sleep(20);
    }
    return NULL;
}

static hi_void *key_task(hi_void *arg)
{
    (void)arg;
    if (hi_io_set_func(HI_IO_NAME_GPIO_12,HI_IO_FUNC_GPIO_12_GPIO) ||
        hi_gpio_set_dir(HI_GPIO_IDX_12,HI_GPIO_DIR_IN) ||
        hi_io_set_pull(HI_IO_NAME_GPIO_12,HI_IO_PULL_UP)) {
        printf("STUDIO7 F2 unavailable\n");return NULL;
    }
    publish(1,1);
    unsigned pressed=0,released=0;
    for (;;) {
        pulse(1);hi_gpio_value v;
        if (!hi_gpio_get_input_val(HI_GPIO_IDX_12,&v)) {
            if (!v) {
                released=0;
                if (pressed<60) pressed++;
            } else if (pressed && ++released>=2) {
                if (pressed>=2) post((Event){pressed>=50?AUTO_MODE:NEXT_PAGE,0,0});
                pressed=0; released=0;
            }
        }
        hi_sleep(20);
    }
    return NULL;
}

static hi_void *display_task(hi_void *arg)
{
    (void)arg;
    printf("BearPi STUDIO7 LVGL 8.3.11 start\n");
    while (panel_init()) hi_sleep(1500);
    publish(0,1);ui_init();
    hi_u32 last=hi_get_milli_seconds(),base=last,spent=0;
    for (;;) {
        hi_u32 begin=hi_get_milli_seconds();
        pulse(0);
        for (int n=0;n<8;n++) {
            Message msg;hi_u32 size=sizeof msg;
            if (hi_msg_queue_wait(queue,&msg,0,&size)) break;
            if (size==sizeof msg) ui_receive(msg.event,(uint32_t)(hi_get_milli_seconds()-msg.sent));
        }
        hi_u32 now=hi_get_milli_seconds();
        service();
        ui_step(now-last);
        hi_u32 end=hi_get_milli_seconds();
        spent+=end-begin;
        if(end-base>=1000){busy_after=spent*100/(end-base);spent=0;base=end;}
        last=now;
        hi_sleep(10);
    }
    return NULL;
}

static hi_u32 start(hi_char *name,unsigned prio,unsigned stack,hi_void *(*fn)(hi_void *))
{
    hi_u32 id=0;
    hi_task_attr attr={0};
    attr.task_name=name; attr.task_prio=prio; attr.stack_size=stack;
    hi_u32 rc=hi_task_create(&id,&attr,fn,NULL);
    printf("STUDIO7 task %s rc=0x%08lx\n",name,(unsigned long)rc);
    return rc;
}

static void StartEnvironment(void)
{
    hi_u32 rc=hi_gpio_init();
    if (rc && rc!=HI_ERR_GPIO_REPEAT_INIT) {printf("STUDIO7 GPIO failed\n");return;}
    if (hi_msg_queue_create(&queue,8,sizeof(Message))) {printf("STUDIO7 queue failed\n");return;}
    if(!hi_msg_queue_create(&mailbox,8,sizeof(Probe)))
        available=!start("stress",22,3072,load_task);
    if (start("gui",20,10240,display_task)) return;
    start("key_f1",18,3072,f1_task);
    start("key_f2",21,3072,key_task);
}
SYS_RUN(StartEnvironment);

uint32_t clock_us(void) { return (uint32_t)hi_get_us(); }
