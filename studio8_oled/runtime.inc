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
static unsigned holds,blocked;
static unsigned level,generation,rejected,available;
static unsigned delivered,delay_sum,longest;
static uint32_t opened;
static volatile unsigned mix;
static unsigned busy_after,producer,attempts,priority=22,producer_ready;
static void report_load(unsigned old,unsigned sent,unsigned lost,unsigned duration)
{
    printf("STUDIO81 END level=%u prio=%u ms=%u attempted=%u failed=%u received=%u mean=%u max=%u holds=%u blocked=%u\n",
        old,priority,duration,sent,lost,delivered,
        delivered?delay_sum/delivered:0,longest,holds,blocked);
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
            printf("STUDIO81 priority unavailable\n");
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
    level=available?value:0;attempts=rejected=holds=blocked=0;
    opened=hi_get_milli_seconds();
    hi_task_unlock();
    delivered=delay_sum=longest=0;
    if(level)printf("STUDIO81 BEGIN level=%u prio=%u drain=%u\n",level,priority,level==4?8u:4u);
}
static void service(void)
{
    if(!available || !level)return;
    unsigned elapsed=hi_get_milli_seconds()-opened;
    if(elapsed>=30000){load_set(0);return;}
    /* Same consumer blackout on both trials. Input and LVGL keep running. */
    if(level>=8 && elapsed%200U<30U){blocked++;return;}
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
    publish(3,1);
    static const unsigned burst[]={0,1,4,12,12,12,12,12,12,12};
    for(;;){
        hi_task_lock();
        unsigned id=generation,v=level;
        hi_task_unlock();
        if(!v || v>9){hi_sleep(100);continue;}
        for(unsigned i=0;i<burst[v];i++){
            /* Pace the same 12 attempts over 3 sub-batches in mode 6. */
            if(v>=6 && i && i%4==0){
                hi_sleep(10);
                hi_task_lock();
                unsigned changed=id!=generation;
                hi_task_unlock();
                if(changed)break;
            }
            /* Reserve room for the next four probes. Only one producer.
               Wait at most 40 ms, then expose overload via real send errors. */
            if((v==7 || v==9) && i%4==0){
                unsigned changed=0;
                for(unsigned wait=0;wait<4 && hi_msg_queue_get_msg_num(mailbox)>4;wait++){
                    hi_sleep(10);
                    hi_task_lock();
                    changed=id!=generation;
                    if(!changed)holds++;
                    hi_task_unlock();
                    if(changed)break;
                }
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
        hi_sleep(v>=6?20:40);
    }
    return NULL;
}

