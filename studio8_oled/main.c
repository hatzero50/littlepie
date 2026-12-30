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
static hi_u32 ids[4],ready[4],failed;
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
    if(index>3)return 0;
    hi_task_lock();
    hi_u32 ok=ready[index],id=ids[index];
    hi_task_unlock();
    hi_task_info info={0};
    if(!ok || hi_task_get_info(id,&info) || !info.stack_size)return 0;
    *out=(TaskView){info.priority,info.curr_used,info.peak_used,info.stack_size,info.overflow_flag};
    return 1;
}
#include "runtime.inc"

static void post(Event e)
{
    Message msg={e,hi_get_milli_seconds()};
    if (hi_msg_queue_send(queue,&msg,0,sizeof msg)) {hi_task_lock();failed++;hi_task_unlock();printf("STUDIO81 queue full\n");}
}

/* GPIO11 is exclusively F1 in this build. Never drive the DHT11 bus. */
static hi_void *f1_task(hi_void *arg)
{
    (void)arg;
    if(hi_io_set_func(HI_IO_NAME_GPIO_11,HI_IO_FUNC_GPIO_11_GPIO) ||
       hi_gpio_set_dir(HI_GPIO_IDX_11,HI_GPIO_DIR_IN) ||
       hi_io_set_pull(HI_IO_NAME_GPIO_11,HI_IO_PULL_UP)){
        printf("STUDIO81 F1 unavailable\n");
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
        printf("STUDIO81 F2 unavailable\n");return NULL;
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
    printf("BearPi STUDIO81 LVGL 8.3.11 start\n");
    while (panel_init()) hi_sleep(1500);
    publish(0,1);ui_init();
    hi_u32 last=hi_get_milli_seconds(),base=last,spent=0;
    unsigned wait_ms=0;
    for (;;) {
        /* A queued key wakes the GUI immediately, including during idle. */
        Message first;hi_u32 len=sizeof first;
        hi_u32 rc=hi_msg_queue_wait(queue,&first,wait_ms,&len);
        hi_u32 begin=hi_get_milli_seconds();
        pulse(0);
        if(!rc && len==sizeof first)ui_receive(first.event,begin-first.sent);
        for (int n=1;n<8;n++) {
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
        wait_ms=ui_wait_ms();
    }
    return NULL;
}

static hi_u32 start(hi_char *name,unsigned prio,unsigned stack,hi_void *(*fn)(hi_void *))
{
    hi_u32 id=0;
    hi_task_attr attr={0};
    attr.task_name=name; attr.task_prio=prio; attr.stack_size=stack;
    hi_u32 rc=hi_task_create(&id,&attr,fn,NULL);
    printf("STUDIO81 task %s rc=0x%08lx\n",name,(unsigned long)rc);
    return rc;
}

static void StartEnvironment(void)
{
    hi_u32 rc=hi_gpio_init();
    if (rc && rc!=HI_ERR_GPIO_REPEAT_INIT) {printf("STUDIO81 GPIO failed\n");return;}
    if (hi_msg_queue_create(&queue,8,sizeof(Message))) {printf("STUDIO81 queue failed\n");return;}
    if(!hi_msg_queue_create(&mailbox,8,sizeof(Probe)))
        available=!start("stress",22,2048,load_task);
    if (start("gui",20,6144,display_task)) return;
    start("key_f1",18,2048,f1_task);
    start("key_f2",21,2048,key_task);
}
SYS_RUN(StartEnvironment);

uint32_t clock_us(void) { return (uint32_t)hi_get_us(); }
