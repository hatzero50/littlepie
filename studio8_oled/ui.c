#include "lvgl/lvgl.h"
#include "panel.h"
#include <stdio.h>
#include <string.h>

#define WIDTH 128
#define HEIGHT 64
static lv_color_t draw[WIDTH * 8];
static lv_disp_draw_buf_t buffer;
static lv_disp_drv_t driver;
static unsigned char frame[8][WIDTH];
enum { FULL, SPAN, SPLIT, ADAPT };
static unsigned mode=ADAPT,errors,frames,bytes_sent;
static unsigned char dirty[8][16];
extern uint32_t clock_us(void);
static void mark(unsigned p,unsigned x)
{
    dirty[p][x>>3]|=1u<<(x&7);
}
/* 5 bytes for address + positioning. Each data packet adds address and control. */
static unsigned cost(unsigned len)
{
    return 5+len+2*((len+STUDIO_PACKET-1)/STUDIO_PACKET);
}
static unsigned transitions,wire,fail_streak,retry_at,restores;
static unsigned fault_once,failed_at,recovery_failures;
static void send_span(unsigned p,unsigned l,unsigned r)
{
    if(fault_once || panel_write(p,l,r,frame[p])){
        fault_once=0;
        for(unsigned x=l;x<=r;x++)mark(p,x);
        if(errors++%20==0)printf("STUDIO81 retry page=%u\n",p);
    }else {
        bytes_sent+=r-l+1;
        wire+=cost(r-l+1);
    }
}
/* Minimise modeled wire bytes over all partitions of ordered changed columns.
   dp[i] is the cheapest suffix starting at col[i]. Prefer fewer spans on ties. */
static void commit(void)
{
    static unsigned char col[128],next[128];
    /* Each suffix fits in one 149-byte page. Candidates stay unsigned. */
    static unsigned char dp[129];
    unsigned prior=errors;
    if(fail_streak && (int32_t)(lv_tick_get()-retry_at)<0)return;
    if(fail_streak>=3){
        retry_at=lv_tick_get()+1000;
        unsigned rc=panel_recover();
        if(rc){
            recovery_failures++;
            printf("STUDIO81 I2C stage=init rc=0x%08lx failures=%u\n",(unsigned long)rc,recovery_failures);
            return;
        }
        memset(dirty,255,sizeof dirty);
        restores++;
    }
    for(unsigned p=0;p<8;p++){
        unsigned n=0;
        for(unsigned x=0;x<128;x++)
            if(dirty[p][x>>3]&(1u<<(x&7)))col[n++]=x;
        memset(dirty[p],0,16);
        if(mode==FULL){send_span(p,0,127);continue;}
        if(!n)continue;
        if(mode==SPAN || col[n-1]-col[0]+1u==n){send_span(p,col[0],col[n-1]);continue;}
        dp[n]=0;
        for(int i=(int)n-1;i>=0;i--){
            /* Never split adjacent changed columns: merging removes a header.
               Only evaluate run starts and ends. A gap >=8 costs more than
               the maximum saving of 5 header + 2 packet bytes. */
            if(mode==ADAPT && i && col[i]==col[i-1]+1)continue;
            dp[i]=255;
            for(unsigned j=(unsigned)i;j<n;j++){
                if(mode==ADAPT){
                    if(j>(unsigned)i && col[j]-col[j-1]>8)break;
                    if(j+1<n && col[j+1]==col[j]+1)continue;
                }
                transitions++;
                unsigned v=cost(col[j]-col[i]+1)+dp[j+1];
                if(v<=dp[i]){dp[i]=(unsigned char)v;next[i]=(unsigned char)(j+1);}
            }
        }
        for(unsigned i=0;i<n;i=next[i])send_span(p,col[i],col[next[i]-1]);
    }
    if(errors!=prior){
        if(!fail_streak)failed_at=lv_tick_get();
        if(fail_streak<3)fail_streak++;
        retry_at=lv_tick_get()+(fail_streak>=3?1000:fail_streak==2?200:100);
    }else{
        if(fail_streak)printf("STUDIO81 recovered resets=%u errors=%u elapsed_ms=%u\n",restores,errors,(unsigned)(lv_tick_get()-failed_at));
        fail_streak=0;
    }
}

static void flush(lv_disp_drv_t *drv,const lv_area_t *a,lv_color_t *src)
{
    for (int y=a->y1;y<=a->y2;y++) {
        unsigned p=y>>3;
        unsigned char bit=1u<<(y&7);
        for (int x=a->x1;x<=a->x2;x++,src++) {
            unsigned char old=frame[p][x];
            unsigned char next=lv_color_brightness(*src)>=110 ? old|bit : old&~bit;
            if (next==old) continue;
            frame[p][x]=next;
            mark(p,(unsigned)x);
        }
    }
    if (lv_disp_flush_is_last(drv)) {
        unsigned before=bytes_sent,prior=errors;
        commit();
        if(before!=bytes_sent && prior==errors) frames++;
    }
    lv_disp_flush_ready(drv);
}

#include "glyphs.h"
static lv_obj_t *caption(lv_obj_t *parent,const char *text)
{
    lv_obj_t *obj=lv_label_create(parent);
    lv_obj_set_style_text_color(obj,lv_color_white(),0);
    lv_obj_set_style_text_font(obj,&mono_cn,0);
    lv_label_set_text(obj,text);
    return obj;
}

#include "env.h"
enum { WAVE, TASKS, QUEUE, PROGRESS, SPARSE, SCROLL, SYSTEM, ENVIRONMENT, TOUR, TRACE, PRESSURE, TREND, MENU, PIG };
#include "pig.h"
static lv_obj_t *title,*badge,*a,*b,*line,*bar;
static lv_point_t pts[31];
static unsigned page,automatic,rotation,phase,up,age,seen,fps,last_frames,window;

static Event sample;

static void show(lv_obj_t *o,int on)
{
    if(on) lv_obj_clear_flag(o,LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);
}

static void wave(void)
{
    static const int y[]={14,14,14,14,13,10,13,14,14,17,1,27,9,14,14,14,12,8,7,10,13,14,14,14};
    for(unsigned i=0;i<31;i++){
        pts[i].x=i*4;
        pts[i].y=y[(i+phase)%24];
    }
    lv_line_set_points(line,pts,31);
    lv_obj_invalidate(line);
}

static lv_obj_t *dots[2];
static lv_obj_t *icons[3];
static unsigned cursor,view,keys,samples,peak,recent,running,trial,step,profile,run_id;
static unsigned start_bytes,start_errors,start_count,total_us,round_no;
static unsigned elapsed[4][4],load_bytes[4][4],good[4];
static const char *const modes[]={"全屏","单段","分段","自动"};
static const char *const names[]={"动态波形","任务监控","消息队列","进度实验","双点实验","波形实验","系统状态","按键状态","自动轮播","任务轨迹","队列压测","性能趋势"};
static const char *const symbols[]={"","","","","","","","","","","",""};
static const char *const tasks[]={"图形","按键","F1"};
static const unsigned speeds[]={80,40,160};
static unsigned throttled;
static unsigned wave_period(void)
{
    unsigned requested=speeds[view%3];
    return throttled && requested<80?80:requested;
}
/* Four rotations give each strategy each position once. */
static unsigned median(unsigned v[4])
{
    unsigned lo=v[0],hi=lo;
    for(unsigned i=1;i<4;i++){
        if(v[i]<lo)lo=v[i];
        if(v[i]>hi)hi=v[i];
    }
    return (v[0]+v[1]+v[2]+v[3]-lo-hi)/2;
}
static void gauge(unsigned pct)
{
    show(bar,1);
    lv_bar_set_value(bar,pct>100?100:(int)pct,LV_ANIM_OFF);
}
static void menu(void)
{
    lv_label_set_text(title,names[cursor]);
    lv_label_set_text_fmt(badge,"%u/12",cursor+1);
    for(unsigned i=0;i<3;i++){
        lv_obj_t *o=icons[i];
        int on=i==cursor%3;
        lv_label_set_text(o,symbols[cursor/3*3+i]);
        lv_obj_set_style_bg_opa(o,on?LV_OPA_COVER:LV_OPA_TRANSP,0);
        lv_obj_set_style_text_color(o,on?lv_color_black():lv_color_white(),0);
    }
    lv_label_set_text(b,cursor==TOUR?"长按F1实验":"短按选 长按进");
}
static lv_obj_t *rows[3];
static lv_point_t ticks[3][120];
static unsigned history[3][31],lagchart[31],metric[3],display_ms;

static void append(unsigned *values,unsigned v)
{
    memmove(values,values+1,30*sizeof(unsigned));values[30]=v;
}
static void plot(unsigned *values,unsigned ceiling)
{
    for(unsigned i=0;i<31;i++){
        unsigned v=values[i];
        pts[i].x=i*4;pts[i].y=27-(v>=ceiling?26:v*26/ceiling);
    }
    lv_line_set_points(line,pts,31);lv_obj_invalidate(line);
}
static void activity(void)
{
    unsigned char cells[30];trace_read(cells);
    for(unsigned i=0;i<3;i++){
        for(unsigned k=0;k<30;k++){
            int x=4*k,y=(cells[k]&(1u<<i))?1:6;
            lv_point_t *q=ticks[i]+4*k;
            q[0]=(lv_point_t){x,6};q[1]=(lv_point_t){x,y};
            q[2]=(lv_point_t){x+2,y};q[3]=(lv_point_t){x+2,6};
        }
        lv_line_set_points(rows[i],ticks[i],120);lv_obj_invalidate(rows[i]);
    }
    lv_label_set_text(badge,"活动");lv_label_set_text(b,"图形 F2 F1");
}
static void pressure(void)
{
    Lab s=lab_read();
    /* Heavy baseline, larger drain, higher producer priority, paced bursts. */
    static const char *const labels[]={"停止","轻载","中载","重载","队8","优19","3-4","自动","B-F","B-A"};
    lv_label_set_text(badge,labels[s.level]);
    if(!s.available){lv_label_set_text(b,"任务未启动");return;}
    if(!s.level){lv_label_set_text(b,"短按启动");return;}
    if((rotation/2000)%2==0){
        if(s.count)lv_label_set_text_fmt(b,"均值 %u ms",s.mean);
        else lv_label_set_text(b,"等待消息");
    }else lv_label_set_text_fmt(b,"失败 %u",s.failed);
}
static void trends(void)
{
    unsigned i=view%3;
    static const char *const tag[]={"帧率","内存","图形"};
    lv_label_set_text(badge,tag[i]);
    plot(history[i],i?100:30);
    if(!i)lv_label_set_text_fmt(b,"%u FPS",metric[i]);
    else lv_label_set_text_fmt(b,i==1?"LVGL %u%%":"耗时 %u%%",metric[i]);
}
static void log_lab(void)
{
    Lab s=lab_read();
    printf("STUDIO81 LAB level=%u received=%u failed=%u mean_ms=%u max_ms=%u fps=%u lv_mem_pct=%u gui_wall_pct=%u\n",
        s.level,s.count,s.failed,s.mean,s.maximum,metric[0],metric[1],metric[2]);
}

static void render(void)
{
    for(unsigned i=0;i<3;i++)show(icons[i],page==MENU);
    for(unsigned i=0;i<2;i++)show(dots[i],0);
    for(unsigned i=0;i<3;i++)show(rows[i],page==TRACE);
    show(line,page==WAVE || page==PRESSURE || page==TREND);
    show(a,page!=MENU && page!=WAVE && page<TRACE);show(bar,0);
    if(page==MENU){menu();return;}
    lv_label_set_text(title,names[page]);
    lv_label_set_text(badge,automatic?"自动":"返回");
    if(page==TRACE)activity();
    else if(page==PRESSURE){plot(lagchart,200);pressure();}
    else if(page==TREND)trends();
    else if(page==WAVE){
        wave();
        lv_label_set_text(badge,automatic?"自动":"模拟");
        if(fps)lv_label_set_text_fmt(b,"%u ms   %u FPS",wave_period(),fps);
        else lv_label_set_text_fmt(b,"%u ms   -- FPS",wave_period());
    }else if(page==TASKS){
        TaskView m;
        unsigned i=automatic?(rotation/2000)%3:view%3;
        lv_label_set_text(badge,tasks[i]);
        if(!task_view(i,&m) || !m.size){
            lv_label_set_text(a,"等待任务");lv_label_set_text(b,"暂无数据");
        }else{
            unsigned pct=m.peak>m.size?100:m.peak*100/m.size;
            gauge(pct);
            lv_label_set_text_fmt(a,"优先级 %u",m.priority);
            if(m.overflow)lv_label_set_text(b,"栈溢出");
            else if(m.peak>m.size)lv_label_set_text(b,"峰值未知");
            else lv_label_set_text_fmt(b,"栈峰值 %u%%",pct);
        }
    }else if(page==QUEUE){
        unsigned i=automatic?(rotation/2000)%3:view%3;
        if(i==0){
            lv_label_set_text_fmt(a,"按键 %u",keys);
            lv_label_set_text_fmt(b,"F1 %u",samples);
        }else if(i==1){
            lv_label_set_text_fmt(a,"最近 %u ms",recent);
            lv_label_set_text_fmt(b,"峰值 %u ms",peak);
        }else{
            lv_label_set_text_fmt(a,"发送失败 %u",queue_failures());
            lv_label_set_text_fmt(b,"写屏错误 %u",errors);
        }
    }else if(page>=PROGRESS && page<=SCROLL){
        unsigned m=view%4;
        lv_label_set_text(badge,modes[m]);
        if(good[m]){
            unsigned t=(median(elapsed[m])+600)/1200;
            lv_label_set_text_fmt(a,"%u.%u ms",t/10,t%10);
            lv_label_set_text_fmt(b,"%u B",median(load_bytes[m]));
        }else{
            lv_label_set_text(a,"本组无效");lv_label_set_text(b,"长按返回");
        }
    }else if(page==SYSTEM){
        lv_mem_monitor_t mem;lv_mem_monitor(&mem);gauge(mem.used_pct);
        lv_label_set_text_fmt(a,"内存 %u%%",(unsigned)mem.used_pct);
        lv_label_set_text_fmt(b,"运行 %u s",up/1000);
    }else if(seen && sample.kind==OK_SAMPLE && age<12000){
        int t=sample.temp10,r=sample.rh10;
        lv_label_set_text_fmt(a,"温度 %d.%d C",t/10,t%10);
        lv_label_set_text_fmt(b,"湿度 %d.%d%%",r/10,r%10);
    }else{
        lv_label_set_text(a,"F1  IO11");lv_label_set_text(b,"F2  IO12");
    }
}
static void enter(unsigned dest)
{
    rotation=0;window=0;last_frames=frames;fps=0;view=0;
    if(page==PRESSURE){log_lab();load_set(0);}
    if(dest==PRESSURE){load_set(0);memset(lagchart,0,sizeof lagchart);}
    display_ms=0;
    page=dest;throttled=0;
    show(pig_layer,page==PIG);
    if(page==PIG){
        pig_ms=0;pig_jump=560;feed_ms=1600;
        lv_obj_invalidate(pig_layer);
        return;
    }
    if(dest>=PROGRESS && dest<=SCROLL){
        profile=dest-PROGRESS;run_id++;running=1;trial=round_no=step=0;
        for(unsigned i=0;i<4;i++)good[i]=1;
        for(unsigned i=0;i<3;i++)show(icons[i],0);
        return;
    }
    render();
}
/* Rotate order each round. UI changes and time spent asleep are outside measurement. */
static void bench_step(void)
{
    lv_disp_t *display=lv_disp_get_default();
    unsigned m=(trial+round_no)%4;
    if(!step){
        mode=ADAPT;start_errors=errors;
        show(line,profile==2);show(a,profile==0);show(bar,profile==0);
        lv_label_set_text_fmt(title,"第 %u/4 轮",round_no+1);
        lv_label_set_text(badge,modes[m]);
        lv_label_set_text(a,"OpenHarmony");lv_label_set_text(b,"短按取消");
        lv_bar_set_value(bar,0,LV_ANIM_OFF);
        for(unsigned i=0;i<2;i++)show(dots[i],0);
        if(profile==2){phase=0;wave();}
        lv_refr_now(display);
        transitions=wire=0;total_us=0;start_bytes=bytes_sent;start_count=frames;step=1;return;
    }
    mode=m;uint32_t start=clock_us();
    if(profile==0)lv_bar_set_value(bar,(int)step*100/12,LV_ANIM_OFF);
    else if(profile==1){for(unsigned i=0;i<2;i++)show(dots[i],step%2);}
    else{phase=step;wave();}
    lv_refr_now(display);
    total_us+=clock_us()-start;
    mode=ADAPT;
    if(++step<=12)return;
    unsigned ok=errors==start_errors && frames-start_count==12 && total_us>0;
    elapsed[m][round_no]=total_us;load_bytes[m][round_no]=bytes_sent-start_bytes;
    good[m]&=ok;
    printf("STUDIO81 BENCH run=%u profile=%u round=%u mode=%u frames=%u us=%u bytes=%u valid=%u wire=%u dp=%u\n",
        run_id,profile,round_no+1,m,frames-start_count,total_us,bytes_sent-start_bytes,ok,wire,transitions);
    step=0;
    if(++trial<4)return;
    trial=0;if(++round_no<4)return;
    running=0;rotation=0;view=3;window=0;last_frames=frames;fps=0;
    render();lv_refr_now(display);
}
/* 3 independent passes, each with 3 benchmarks and 9 mailbox levels.
   Keep all transitions on the GUI task. Never sleep inside a key callback. */
enum { IDLE, BENCHMARK, LOAD, RETRY_TEST, SOAK };
static unsigned suite,pass_no,stage_start,expected_errors,interactive;
static unsigned minute,starting_frames,last_probe;
static void snapshot(void)
{
    lv_mem_monitor_t m;
    lv_mem_monitor(&m);
    printf("STUDIO81 SNAP pass=%u pool=%u free=%u largest=%u frag=%u errors=%u resets=%u\n",
        pass_no,(unsigned)m.total_size,(unsigned)m.free_size,(unsigned)m.free_biggest_size,
        (unsigned)m.frag_pct,errors,restores);
    for(unsigned i=0;i<4;i++){
        TaskView t;
        if(task_view(i,&t)){
            printf("STUDIO81 STACK id=%u used=%u peak=%u size=%u overflow=%u\n",
                i,t.used,t.peak,t.size,t.overflow);
        }else printf("STUDIO81 STACK id=%u unavailable\n",i);
    }
}
static void finish_suite(const char *status)
{
    suite=IDLE;running=automatic=fault_once=0;mode=ADAPT;
    enter(MENU);
    printf("STUDIO81 SUITE %s pass=%u\n",status,pass_no);
}
static void next_load(unsigned n)
{
    load_set(n);
    if(lab_read().level!=n){finish_suite("unavailable");return;}
    stage_start=up;rotation=0;
    memset(lagchart,0,sizeof lagchart);
    render();
}
/* Always sample on WAVE after the same 60 s workload. */
static int health(void)
{
    lv_mem_monitor_t m;
    lv_mem_monitor(&m);
    unsigned ok=lv_mem_test()==LV_RES_OK && !queue_failures();
    printf("STUDIO81 SOAK minute=%u ms=%u frames=%u free=%u largest=%u frag=%u ok=%u errors=%u hz=%u\n",
        minute,up-stage_start,frames-starting_frames,(unsigned)m.free_size,
        (unsigned)m.free_biggest_size,(unsigned)m.frag_pct,ok,errors,panel_rate());
    for(unsigned i=0;i<4;i++){
        TaskView t;
        if(!task_view(i,&t) || t.overflow || !t.peak || t.peak>=t.size)return 0;
        printf("STUDIO81 WATER id=%u peak=%u size=%u overflow=%u\n",i,t.peak,t.size,t.overflow);
    }
    return ok && (minute==0 || frames!=last_probe);
}
static void advance_suite(void)
{
    if(suite==BENCHMARK && !running){
        for(unsigned i=0;i<4;i++)if(!good[i]){finish_suite("invalid");return;}
        if(profile<2){enter(PROGRESS+profile+1);return;}
        suite=LOAD;enter(PRESSURE);next_load(1);
    }else if(suite==LOAD && up-stage_start>=12000){
        unsigned n=lab_read().level;
        if(!n){finish_suite("timeout");return;}
        if(n<9){next_load(n+1);return;}
        load_set(0);snapshot();
        if(pass_no<3){
            pass_no++;suite=BENCHMARK;enter(PROGRESS);
        }else{
            /* Fail exactly one software write, never disconnect the bus. */
            suite=RETRY_TEST;stage_start=up;
            printf("STUDIO81 INJECT once\n");
            fault_once=1;mark(0,0);commit();
        }
    }else if(suite==RETRY_TEST){
        if(!fail_streak){
            if(errors!=expected_errors+1){finish_suite("invalid");return;}
            expected_errors=errors;
            suite=SOAK;minute=0;
            enter(WAVE);lv_refr_now(lv_disp_get_default());
            stage_start=up;starting_frames=last_probe=frames;
            if(!health())finish_suite("health_error");
        }else if(up-stage_start>=5000)finish_suite("timeout");
    }else if(suite==SOAK){
        unsigned elapsed_ms=up-stage_start;
        static const unsigned cycle[]={WAVE,TASKS,QUEUE,TRACE,PIG,WAVE};
        unsigned dest=cycle[(elapsed_ms/10000U)%6U];
        if(page!=dest)enter(dest);
        if(elapsed_ms>=(minute+1)*60000U){
            minute++;
            if(!health()){finish_suite("health_error");return;}
            last_probe=frames;
            if(minute==30)finish_suite("complete");
        }
    }
}
#include "desktop.inc"
static void dispatch(Event e,uint32_t lag)
{
    if(!title)return;
    recent=lag;if(lag>peak)peak=lag;
    if(e.kind<=PIN_FAULT){
        sample=e;seen=1;age=lag;
        if(!running && (page==ENVIRONMENT || page==QUEUE))render();
        return;
    }
    interactive=1;
    if(suite){finish_suite("cancel");return;}
    if(screen9!=LEGACY9){key9(e.kind);return;}
    if(page==MENU && e.kind==F1_LONG && cursor!=TOUR){
        go9(HOME9);return;
    }
    if(page==MENU && cursor==TOUR && e.kind==F1_LONG && !fail_streak){
        printf("STUDIO81 SUITE start hz=%u packet=%u\n",panel_rate(),STUDIO_PACKET);
        pass_no=1;expected_errors=errors;suite=BENCHMARK;
        snapshot();enter(PROGRESS);return;
    }
    keys++;if(e.kind==F1_TAP || e.kind==F1_LONG)samples++;
    if(page==PIG){
        if(e.kind==F1_TAP){pig_jump=0;feed_ms=1600;}
        else if(e.kind==NEXT_PAGE){feed_ms=0;pig_jump=560;}
        else {enter(MENU);return;}
        lv_obj_invalidate(pig_layer);
        return;
    }
    if(e.kind==F1_TAP || e.kind==F1_LONG){
        if(page==MENU && !running && !automatic)enter(PIG);
        return;
    }

    if(running || automatic){
        running=automatic=0;mode=ADAPT;enter(MENU);return;
    }
    if(page==MENU){
        if(e.kind==NEXT_PAGE){cursor=(cursor+1)%MENU;render();}
        else if(cursor==TOUR){automatic=1;enter(WAVE);}
        else enter(cursor);
    }else if(e.kind==AUTO_MODE)enter(MENU);
    else if(page==PRESSURE){
        Lab s=lab_read();
        if(s.level)log_lab();
        load_set((s.level+1)%10);rotation=0;
        memset(lagchart,0,sizeof lagchart);render();
    }
    else if(page==TRACE || page==SYSTEM || page==ENVIRONMENT)enter(MENU);
    else{view=(view+1)%((page>=PROGRESS && page<=SCROLL)?4:3);rotation=0;render();}
}


/* Only the GUI task touches the registered LVGL keypad. Each queue
   message already represents a debounced gesture, so emit a press/release. */
static lv_indev_drv_t keypad;
static lv_group_t *focus;
static unsigned gesture,gesture_lag,down,routed;
static void read_key(lv_indev_drv_t *drv,lv_indev_data_t *data)
{
    (void)drv;
    static const uint32_t codes[]={LV_KEY_RIGHT,LV_KEY_LEFT,LV_KEY_UP,LV_KEY_DOWN};
    data->key=codes[gesture];
    data->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;
    data->continue_reading=down;
    down=0;
}
static void on_key(lv_event_t *event)
{
    uint32_t key=lv_event_get_key(event);
    unsigned kind=key==LV_KEY_RIGHT?NEXT_PAGE:key==LV_KEY_LEFT?AUTO_MODE:
                  key==LV_KEY_UP?F1_TAP:F1_LONG;
    routed++;
    dispatch((Event){kind,0,0},gesture_lag);
}
static void sync_focus(void)
{
    if(focus)lv_group_focus_obj(page==MENU?icons[cursor%3]:page==PIG?pig_layer:title);
}
static void init_keys(void)
{
    lv_indev_drv_init(&keypad);
    keypad.type=LV_INDEV_TYPE_KEYPAD;keypad.read_cb=read_key;
    lv_indev_t *dev=lv_indev_drv_register(&keypad);
    if(dev)focus=lv_group_create();
    if(!focus){printf("STUDIO81 keypad fallback\n");return;}
    lv_obj_t *targets[]={icons[0],icons[1],icons[2],title,pig_layer};
    for(unsigned i=0;i<5;i++){
        lv_group_add_obj(focus,targets[i]);
        lv_obj_add_event_cb(targets[i],on_key,LV_EVENT_KEY,NULL);
    }
    lv_indev_set_group(dev,focus);
    sync_focus();
    printf("STUDIO81 keypad ready\n");
}
void ui_receive(Event e,uint32_t lag)
{
    if(e.kind>F1_LONG)return;
    if(!focus || e.kind<NEXT_PAGE){dispatch(e,lag);return;}
    sync_focus();
    gesture=e.kind-NEXT_PAGE;gesture_lag=lag;down=1;
    lv_indev_read_timer_cb(keypad.read_timer);
    sync_focus();
}

void ui_init(void)
{
    lv_init();
    memset(dirty,255,sizeof dirty);
    lv_disp_draw_buf_init(&buffer,draw,NULL,WIDTH*8);
    lv_disp_drv_init(&driver);
    driver.hor_res=WIDTH;driver.ver_res=HEIGHT;
    driver.draw_buf=&buffer;driver.flush_cb=flush;
    lv_disp_t *display=lv_disp_drv_register(&driver);
    if(!display){printf("STUDIO81 display failed\n");return;}
    lv_obj_t *scr=lv_scr_act();
    lv_obj_clear_flag(scr,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(scr,lv_color_black(),0);
    lv_obj_set_style_bg_opa(scr,LV_OPA_COVER,0);
    title=caption(scr,"图形系统");lv_obj_set_pos(title,3,0);
    badge=caption(scr,"LVGL");
    lv_obj_set_style_text_color(badge,lv_color_black(),0);
    lv_obj_set_style_bg_color(badge,lv_color_white(),0);
    lv_obj_set_style_bg_opa(badge,LV_OPA_COVER,0);
    lv_obj_set_style_pad_hor(badge,3,0);
    lv_obj_align(badge,LV_ALIGN_TOP_RIGHT,-3,0);
    a=caption(scr,"OpenHarmony");b=caption(scr,"启动");
    lv_obj_align(a,LV_ALIGN_TOP_MID,0,19);
    lv_obj_align(b,LV_ALIGN_TOP_MID,0,46);
    line=lv_line_create(scr);lv_obj_set_size(line,124,29);
    lv_obj_set_pos(line,4,18);
    lv_obj_set_style_line_color(line,lv_color_white(),0);
    lv_obj_set_style_line_width(line,2,0);
    show(line,0);
    bar=lv_bar_create(scr);
    lv_obj_set_size(bar,116,7);lv_obj_set_pos(bar,6,38);
    lv_obj_set_style_border_width(bar,1,0);
    lv_obj_set_style_border_color(bar,lv_color_white(),0);
    lv_obj_set_style_bg_opa(bar,LV_OPA_COVER,LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(bar,lv_color_white(),LV_PART_INDICATOR);

    for(unsigned i=0;i<2;i++){
        dots[i]=lv_obj_create(scr);
        lv_obj_remove_style_all(dots[i]);
        lv_obj_set_size(dots[i],8,8);
        lv_obj_set_pos(dots[i],i?116:4,32);
        lv_obj_set_style_bg_color(dots[i],lv_color_white(),0);
        lv_obj_set_style_bg_opa(dots[i],LV_OPA_COVER,0);
        show(dots[i],0);
    }
    for(unsigned i=0;i<3;i++){
        icons[i]=caption(scr,"");
        lv_obj_set_pos(icons[i],6+41*i,20);
        lv_obj_set_style_pad_hor(icons[i],9,0);
        lv_obj_set_style_pad_ver(icons[i],3,0);
        lv_obj_set_style_bg_color(icons[i],lv_color_white(),0);
    }
    for(unsigned i=0;i<3;i++){
        rows[i]=lv_line_create(scr);lv_obj_set_size(rows[i],122,8);
        lv_obj_set_pos(rows[i],4,18+i*9);
        lv_obj_set_style_line_color(rows[i],lv_color_white(),0);
        lv_obj_set_style_line_width(rows[i],1,0);
        show(rows[i],0);
    }
    pig_layer=lv_obj_create(scr);
    lv_obj_remove_style_all(pig_layer);
    lv_obj_clear_flag(pig_layer,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(pig_layer,WIDTH,HEIGHT);
    lv_obj_set_style_bg_color(pig_layer,lv_color_black(),0);
    lv_obj_set_style_bg_opa(pig_layer,LV_OPA_COVER,0);
    lv_obj_add_event_cb(pig_layer,draw9,LV_EVENT_DRAW_MAIN_END,NULL);
    lv_obj_add_event_cb(pig_layer,pig_draw,LV_EVENT_DRAW_MAIN_END,NULL);
    enter(MENU);init_keys();init9(scr);lv_refr_now(display);
    printf("STUDIO81 LVGL first frame errors=%u\n",errors);
}
void ui_step(unsigned elapsed_ms)
{
    if(!title)return;
    unsigned old=up;up+=elapsed_ms;
    if(age<12000)age+=elapsed_ms;
    lv_tick_inc(elapsed_ms);
    tick9(elapsed_ms);
    if(suite && suite!=RETRY_TEST && (errors!=expected_errors || fail_streak)){
        finish_suite("display_error");return;
    }
    if(fail_streak){
        commit(); /* Retry even if LVGL has no new invalidated rectangles. */
        if(running){
            running=0;mode=ADAPT;enter(MENU);
            printf("STUDIO81 BENCH aborted display error\n");
        }
    }
    if(running){interactive=0;bench_step();return;}
    if(suite){
        advance_suite();
        if(running || suite==RETRY_TEST)return;
    }
    if(interactive){interactive=0;lv_refr_now(lv_disp_get_default());}
    rotation+=elapsed_ms;window+=elapsed_ms;
    unsigned update=window>=1000;
    if(update){
        fps=(frames-last_frames)*1000/window;window=0;last_frames=frames;
    }
    if(update){
        lv_mem_monitor_t mem;lv_mem_monitor(&mem);
        if(page==SYSTEM || page==TREND || page==PRESSURE)printf("STUDIO81 MEM pool=%u peak=%u free=%u largest=%u frag=%u keys=%u errors=%u resets=%u\n",
            (unsigned)mem.total_size,(unsigned)mem.max_used,(unsigned)mem.free_size,
            (unsigned)mem.free_biggest_size,(unsigned)mem.frag_pct,routed,errors,restores);
        metric[0]=fps;metric[1]=mem.used_pct;metric[2]=lab_read().wall;
        /* Hysteresis applies only to live animation, never to timed trials. */
        if(page==WAVE){
            if(metric[2]>=80)throttled=1;
            else if(metric[2]<=50)throttled=0;
        }
        for(unsigned i=0;i<3;i++)append(history[i],metric[i]);
        if(page==PRESSURE || page==TREND)log_lab();
    }
    if(page==PIG){
        unsigned before=pig_ms;
        pig_ms=(pig_ms+elapsed_ms)%3200;
        unsigned step=pig_jump/80, food=feed_ms/80;
        pig_jump=elapsed_ms>=560-pig_jump?560:pig_jump+elapsed_ms;
        feed_ms=elapsed_ms>=1600-feed_ms?1600:feed_ms+elapsed_ms;
        if(step!=pig_jump/80 || food!=feed_ms/80 || before/160!=pig_ms/160)
            lv_obj_invalidate(pig_layer);
        lv_timer_handler();
        return;
    }
    display_ms+=elapsed_ms;
    if((page==TRACE || page==PRESSURE) && display_ms>=250){
        display_ms=0;
        if(page==PRESSURE)append(lagchart,lab_read().mean);
        render();
    }
    if(automatic && rotation>=6000){
        unsigned dest=page==WAVE?TASKS:page==TASKS?QUEUE:page==QUEUE?SYSTEM:page==SYSTEM?ENVIRONMENT:WAVE;
        enter(dest);
    }else if(page!=MENU && update)render();
    unsigned period=wave_period();
    if(page==WAVE && old/period!=up/period){phase=(phase+1)%24;wave();}
    lv_timer_handler();
}


/* Values are upper bounds on input wait, not fixed sleeps. */
unsigned ui_wait_ms(void)
{
    if(transition9 || screen9==BOOT9 || screen9==ART9 || screen9==TIMER9 || screen9==QUEUE9)return 20;
    if(running || fail_streak || page==PRESSURE || page==PIG || interactive)return 10;
    if(page==WAVE){
        unsigned period=wave_period();
        unsigned left=period-up%period;
        return left>30?30:left;
    }
    if(page==TRACE)return 30;
    return page==MENU?100:50;
}
