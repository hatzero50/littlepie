#include "../studio8_oled/ui.c"
#include <assert.h>
static unsigned char panel[8][128],ref[3][12][8][128];
static unsigned missing;
unsigned panel_contrast(unsigned value){return value>255;}
unsigned panel_rate(void){return STUDIO_RATE;}
unsigned panel_recover(void){return missing;}
static unsigned us,fail,offline;
uint32_t clock_us(void){return us;}
unsigned panel_write(unsigned p,unsigned l,unsigned r,const unsigned char *src){
    assert(p<8&&l<=r&&r<128);
    if(fail){fail=0;return 1;}
    memcpy(panel[p]+l,src+l,r-l+1);
    us+=cost(r-l+1)*90;
    return 0;
}
static void press(unsigned kind){ui_receive((Event){kind,0,0},7);}
static void snap(int i){
    for(int j=0;j<10;j++)ui_step(10);
    char name[64];sprintf(name,"work/v7%d.raw",i);
    FILE *f=fopen(name,"wb");assert(f);fwrite(panel,1,1024,f);fclose(f);
}
int task_view(unsigned i,TaskView *m){
    *m=(TaskView){20+i,400,1500,3072,0};return !offline;
}
unsigned queue_failures(void){return 0;}
static void open_item(unsigned i){
    assert(page==MENU);
    for(unsigned j=0;cursor!=i;j++){assert(j<12);press(NEXT_PAGE);}
    press(AUTO_MODE);
}
static Lab sim={1,0,50,12,47,94,38};
Lab lab_read(void){return sim;}
void load_set(unsigned n){sim.level=n;}
void trace_read(unsigned char *out){for(int i=0;i<30;i++)out[i]=(i%4?3:2)|(i==12?4:0);}
static void extra(void){
    mode=SPLIT;enter(MENU);open_item(TRACE);snap(9);press(AUTO_MODE);
    open_item(PRESSURE);assert(!sim.level);
    for(int k=1;k<=6;k++){press(NEXT_PAGE);assert(sim.level==(unsigned)k);}
    for(int j=0;j<800;j++){sim.mean=(j/25*53)%200;ui_step(10);}
    snap(10);press(AUTO_MODE);assert(!sim.level);
    open_item(TREND);press(NEXT_PAGE);press(NEXT_PAGE);snap(11);
    press(AUTO_MODE);snap(12);
    for(int i=0;i<60;i++){
        open_item(PRESSURE);press(NEXT_PAGE);press(AUTO_MODE);assert(!sim.level);
        open_item(TRACE);ui_step(250);press(NEXT_PAGE);
        assert(lv_mem_test()==LV_RES_OK);
    }
}

static void desktop_test(void)
{
    snap(90);ui_step(1200);snap(91);assert(screen9==HOME9);
    press(AUTO_MODE);snap(92);
    press(AUTO_MODE);
    for(int i=0;i<4;i++){snap(93+i);press(NEXT_PAGE);}
    press(F1_TAP);unsigned still=animFrame9;ui_step(200);assert(animFrame9==still);
    press(F1_LONG);press(F1_LONG);
    press(NEXT_PAGE);press(AUTO_MODE);snap(97);press(AUTO_MODE);snap(98);
    press(AUTO_MODE);press(NEXT_PAGE);press(AUTO_MODE);press(F1_TAP);press(AUTO_MODE);
    assert(clockSet9 && clock9==7140000);
    press(F1_LONG);press(NEXT_PAGE);press(AUTO_MODE);press(F1_TAP);ui_step(3200);press(NEXT_PAGE);snap(99);
    press(F1_LONG);press(NEXT_PAGE);press(AUTO_MODE);snap(100);
    assert(screen9==CALC9 && watch9>lap9);
    for(const char *p="36x7=";*p;p++)calc9(*p);
    assert(lhs9==25200);calc9('/');calc9('0');calc9('=');assert(err9);
    calc9('C');for(const char *p="1.24-2.5=";*p;p++)calc9(*p);assert(lhs9==-126);
    press(F1_LONG);press(F1_LONG);press(NEXT_PAGE);press(AUTO_MODE);snap(101);
    assert(page==PIG);press(F1_LONG);ui_step(10);
    press(NEXT_PAGE);press(AUTO_MODE);snap(102);press(F1_TAP);
    assert(!lv_obj_has_state(toggle9,LV_STATE_CHECKED));
    press(NEXT_PAGE);press(F1_TAP);assert(lv_slider_get_value(slide9)==70);
    press(F1_LONG);press(NEXT_PAGE);press(AUTO_MODE);snap(103);
    press(AUTO_MODE);for(int i=0;i<210;i++)ui_step(10);
    assert(screen9==RESULT9);snap(104);
    for(int i=0;i<3;i++){press(F1_LONG);press(NEXT_PAGE);press(AUTO_MODE);snap(105+i);}
    assert(!sim.level && screen9==MEM9);
    press(F1_LONG);press(F1_LONG);press(NEXT_PAGE);press(AUTO_MODE);snap(108);
    press(F1_TAP);assert(contrast9==3);
    press(F1_LONG);press(F1_TAP);press(AUTO_MODE);press(NEXT_PAGE);press(AUTO_MODE);
    assert(screen9==LEGACY9 && page==MENU && lv_mem_test()==LV_RES_OK);
    press(F1_LONG);assert(screen9==HOME9);
    press(AUTO_MODE);press(NEXT_PAGE);press(AUTO_MODE);
    assert(suite==BENCHMARK);press(NEXT_PAGE);assert(!suite);
    cursor=0;render();sync_focus();
    puts("STUDIO9 DESKTOP PASS");
}
int main(void){
    ui_init();assert(focus);desktop_test();assert(lv_group_get_focused(focus)==icons[0]);snap(0);open_item(TASKS);assert(lv_group_get_focused(focus)==title);snap(1);
    press(NEXT_PAGE);assert(view==1);offline=1;press(NEXT_PAGE);assert(view==2);
    offline=0;press(AUTO_MODE);open_item(QUEUE);ui_receive((Event){NO_REPLY,0,0},29);
    press(NEXT_PAGE);snap(2);press(AUTO_MODE);
    open_item(PROGRESS);ui_step(10);press(NEXT_PAGE);assert(!running && page==MENU);snap(3);
    for(unsigned t=0;t<3;t++){
        open_item(PROGRESS+t);assert(running);
        for(unsigned j=0;j<208;j++)ui_step(10);
        assert(!running && good[0] && good[1] && good[2] && good[3]);
        if(t==1){assert(median(load_bytes[2])==192);snap(4);}
        if(t==2)snap(5);
        press(NEXT_PAGE);assert(view==0);press(AUTO_MODE);
    }
    open_item(WAVE);for(int j=0;j<140;j++)ui_step(10);snap(6);press(AUTO_MODE);
    open_item(SYSTEM);snap(7);press(AUTO_MODE);
    open_item(ENVIRONMENT);snap(8);press(AUTO_MODE);
    open_item(TOUR);for(int i=0;i<30000;i++)ui_step(10);
    assert(automatic && page==WAVE && lv_mem_test()==LV_RES_OK);
    press(NEXT_PAGE);assert(page==MENU);
    open_item(SPARSE);ui_step(10);fail=1;while(running)ui_step(10);
    assert(page==MENU);ui_step(100);
    open_item(SYSTEM);
    for(unsigned n=0;n<500;n++){
        for(unsigned i=0;i<n%130;i++){
            unsigned x=(i*37+n)%128;frame[0][x]^=1;mark(0,x);
        }
        commit();assert(!memcmp(frame,panel,1024));
    }
    fail=1;frame[0][3]^=1;mark(0,3);commit();assert(memcmp(frame,panel,1024));
    lv_tick_inc(100);commit();assert(!memcmp(frame,panel,1024));
    /* Cross-check all 12 complete frames, including the final state. */
    for(unsigned t=0;t<3;t++){
        lv_disp_t *disp=lv_disp_get_default();
        show(bar,!t);show(a,0);show(line,t==2);
        for(unsigned strategy=0;strategy<4;strategy++){
            mode=strategy;
            lv_bar_set_value(bar,0,LV_ANIM_OFF);
            phase=0;if(t==2)wave();show(dots[0],0);show(dots[1],0);lv_refr_now(disp);
            for(unsigned i=1;i<=12;i++){
                if(t==2){phase=i;wave();}else if(t){show(dots[0],i%2);show(dots[1],i%2);}
                else lv_bar_set_value(bar,(int)i*100/12,LV_ANIM_OFF);
                lv_refr_now(disp);
                assert(!memcmp(panel,frame,1024));
                if(!strategy)memcpy(ref[t][i-1],panel,1024);
                else assert(!memcmp(ref[t][i-1],panel,1024));
            }
        }
    }
    extra();assert(routed>100);
    enter(MENU);snap(13);unsigned home=cursor;
    unsigned char saved[1024];memcpy(saved,panel,1024);
    press(F1_TAP);assert(page==PIG && lv_group_get_focused(focus)==pig_layer);snap(14);assert(memcmp(saved,panel,1024));
    ui_step(2880);snap(15);
    press(F1_TAP);ui_step(140);snap(16);
    press(NEXT_PAGE);ui_step(200);snap(18);ui_step(500);snap(19);
    for(int j=0;j<500;j++)ui_step(10);
    press(AUTO_MODE);snap(17);assert(page==MENU && cursor==home && !memcmp(saved,panel,1024));
    for(int j=0;j<50;j++){press(F1_TAP);ui_step(80);press(F1_TAP);ui_step(220);press(F1_LONG);ui_step(100);}
    assert(page==MENU && lv_mem_test()==LV_RES_OK);
    press(F1_TAP);FILE *out=fopen("work/v7hat.raw","wb");assert(out);for(int i=0;i<80;i++){if(i==41)press(F1_TAP);if(i==53)press(NEXT_PAGE);for(int k=0;k<8;k++)ui_step(10);fwrite(panel,1,1024,out);}fclose(out);puts("PIG PASS");
    fail=1;mark(0,0);commit();
    fail=1;lv_tick_inc(100);commit();
    fail=1;lv_tick_inc(200);commit();
    assert(fail_streak==3);lv_tick_inc(999);commit();assert(restores==0);
    missing=1;lv_tick_inc(1);commit();assert(restores==0 && fail_streak==3);
    missing=0;lv_tick_inc(1000);commit();assert(restores==1 && !fail_streak && !memcmp(frame,panel,1024));
    press(F1_LONG);assert(page==MENU);
    cursor=TOUR;press(F1_LONG);assert(suite==BENCHMARK);
    press(NEXT_PAGE);assert(!suite && !running && page==MENU);
    unsigned prior_errors=errors;
    press(F1_LONG);
    for(unsigned j=0;j<240000 && suite;j++)ui_step(10);
    assert(!suite && minute==30 && pass_no==3 && page==MENU && !fail_streak && errors==expected_errors && errors==prior_errors+1);
    assert(lv_mem_test()==LV_RES_OK);
    ui_step(10);assert(ui_wait_ms()==100);
    open_item(WAVE);press(NEXT_PAGE);
    sim.wall=87;ui_step(1000);assert(wave_period()==80);
    sim.wall=65;ui_step(1000);assert(wave_period()==80);
    sim.wall=40;ui_step(1000);assert(wave_period()==40);
    press(AUTO_MODE);cursor=TOUR;press(F1_LONG);fail=1;
    for(unsigned i=0;i<5 && suite;i++)ui_step(10);
    assert(!suite && !running && page==MENU);
    ui_step(200);assert(!fail_streak);
    lv_mem_monitor_t mm;lv_mem_monitor(&mm);
    printf("HOST peak=%u largest=%u routed=%u\n",(unsigned)mm.max_used,(unsigned)mm.free_biggest_size,routed);
    puts("108/108 full frame comparisons passed");
    puts("STUDIO81 PASS");return 0;
}
