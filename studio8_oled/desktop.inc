/* V9 launcher: scene indices mirror work/art9.py. A single LVGL object
 * composites the immutable 1-bit art into each clipped software draw tile. */
#include "scenes.h"
enum { BOOT9,HOME9,GALLERY9,ART9,TOOLS9,CLOCK9,TIMER9,CALC9,CTRL9,
       LAB9,MEM9,RESULT9,TRACE9,QUEUE9,SET9,LEGACY9 };
static lv_obj_t *desk9,*toggle9,*slide9;
static unsigned screen9,app9,art9,tool9,lab9,setting9,anim9=1,pause9;
static unsigned animFrame9,last9,transition9,from9,contrast9=2,control9;
static unsigned watch9,watchOn9,lap9,clock9,clockSet9,edit9,pick9;
static unsigned compare9,backPig9;
static unsigned char tile9[1024];
static void pixel9(int x,int y,int on)
{
    if((unsigned)x>=128 || (unsigned)y>=64)return;
    unsigned char *p=&tile9[16*y+x/8],mask=128u>>(x%8);
    if(on)*p|=mask;else *p&=~mask;
}
static void box9(int x,int y,int w,int h,int on)
{
    for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++){
        if(on==2)pixel9(i,j,!(tile9[j*16+i/8]&(128u>>(i%8))));
        else pixel9(i,j,on);
    }
}
static void number9(int x,int y,const char *s,int z,int col)
{
    static const char charset[]="0123456789.:+-x/=CE%<> ";
    for(;*s;s++,x+=7*z){
        const char *g=strchr(charset,*s);
        if(!g)continue;
        for(int j=0;j<12;j++)for(int i=0;i<8;i++)
            if(digits[g-charset][j]&(128u>>i))box9(x+i*z,y+j*z,z,z,col);
    }
}
static void hand9(int x,int y,int angle,int r)
{
    int dx=lv_trigo_sin(angle),dy=-lv_trigo_sin(angle+90);
    for(int i=0;i<=r;i++)pixel9(x+i*dx/32767,y+i*dy/32767,1);
}
/* Fixed point hundredths, truncating toward zero. Bound operands so that
 * both multiplication and scaling for division fit into signed int64_t. */
static int32_t lhs9,rhs9;
static unsigned frac9,has9,err9,done9;
static char op9;
static const char keypad9[]="789/<C456x.-123+0=";
static void calc9(char key)
{
    if(key=='C'||err9){
        lhs9=rhs9=0;frac9=has9=err9=done9=0;op9=0;return;
    }
    if(key=='<'){
        if(done9){calc9('C');return;}
        if(frac9==3){rhs9-=rhs9%10;frac9--;}
        else if(frac9==2){rhs9-=rhs9%100;frac9--;}
        else if(frac9)frac9=0;
        else {rhs9=rhs9/1000*100;has9=rhs9!=0;}
        return;
    }
    if(key=='.'||(key>='0'&&key<='9')){
        if(done9)calc9('C');
        has9=1;
        if(key=='.'){if(!frac9)frac9=1;return;}
        if(!frac9){
            if(rhs9<10000000)rhs9=rhs9*10+100*(key-'0');
        }else if(frac9<3){rhs9+=(key-'0')*(frac9==1?10:1);frac9++;}
        return;
    }
    if(has9){
        int64_t v=rhs9;
        if(op9=='+')v=lhs9+v;
        if(op9=='-')v=lhs9-v;
        if(op9=='x')v=lhs9*v/100;
        if(op9=='/'){
            if(!v){err9=1;return;}
            v=(int64_t)lhs9*100/v;
        }
        if(v>99999999 || v< -99999999){err9=1;return;}
        lhs9=(int32_t)v;
    }
    done9=key=='=';op9=done9?0:key;rhs9=0;has9=frac9=0;
}
static void paint9(void)
{
    char s[32];
    unsigned id=0;
    switch(screen9){
    case HOME9:id=1+app9;break;
    case GALLERY9:id=7+art9;break;
    case ART9:id=11+12*art9+animFrame9%12;break;
    case TOOLS9:id=59+tool9;break;
    case CLOCK9:id=62;break;
    case TIMER9:id=63;break;
    case CALC9:id=64;break;
    case CTRL9:id=65;break;
    case LAB9:id=66+lab9;break;
    case MEM9:id=72;break;
    case RESULT9:id=73;break;
    case TRACE9:id=74;break;
    case QUEUE9:id=75;break;
    case SET9:id=76+setting9;break;
    default:break;
    }
    memcpy(tile9,scenes[id],sizeof tile9);
    if(screen9==BOOT9)box9(32,49,(int)(up%1200*64/1200),1,1);
    if(screen9==HOME9 && transition9){
        unsigned n=transition9*42/150;
        for(int y=12;y<48;y++)for(int x=127;x>=0;x--){
            const unsigned char *src=x<(int)n?scenes[from9+1]:scenes[id];
            unsigned u=(x+128-n)%128;
            pixel9(x,y,src[16*y+u/8]&(128u>>(u%8)));
        }
    }
    if(screen9==CLOCK9){
        unsigned sec=clock9/1000;
        hand9(30,31,(sec/120)%360,14);hand9(30,31,(sec/10)%360,19);
        hand9(30,31,sec%60*6,24);box9(29,30,3,3,1);
        lv_snprintf(s,sizeof s,"%02u:%02u",sec/3600,sec/60%60);
        number9(57,22,s,2,1);
        lv_snprintf(s,sizeof s,":%02u",sec%60);number9(85,49,s,1,1);
        if(edit9)box9(edit9==1?58:100,44,25,1,1);
        if(!clockSet9){box9(64,1,64,15,0);number9(74,4,"--:--",1,1);}
    }
    if(screen9==TIMER9){
        unsigned v=watch9/10;
        lv_snprintf(s,sizeof s,"%02u:%02u.%02u",v/6000,v/100%60,v%100);
        number9(8,18,s,2,1);
        number9(108,1,watchOn9?">":"=",1,1);
        if(lap9){
            v=lap9/10;lv_snprintf(s,sizeof s,"%02u:%02u.%02u",v/6000,v/100%60,v%100);
            number9(36,48,s,1,1);
        }else number9(36,48,"--:--.--",1,1);
    }
    if(screen9==CALC9){
        int32_t v=has9?rhs9:lhs9;
        unsigned mag=(unsigned)(v<0?-v:v);
        lv_snprintf(s,sizeof s,"%s%u.%02u",v<0?"-":"",mag/100,mag%100);
        if(frac9==1)s[strlen(s)-2]=0;
        if(frac9==2)s[strlen(s)-1]=0;
        number9(1,3,op9?(char[2]){op9,0}:done9?"=":"",1,1);
        number9(124-(int)strlen(s)*7,3,err9?"E":s,1,1);
        box9(2+21*(pick9%6),21+14*(pick9/6),18,13,2);
    }
    if(screen9==CTRL9){
        lv_snprintf(s,sizeof s,"%u%%",(unsigned)lv_slider_get_value(slide9));
        number9(95,40,s,1,1);number9(37,control9?40:20,">",1,1);
    }
    if(screen9==SET9){
        lv_snprintf(s,sizeof s,"%u%%",contrast9*25);
        number9(95,17,s,1,setting9!=0);number9(99,33,anim9?">>":"--",1,setting9!=1);
    }
    if(screen9==MEM9){
        lv_mem_monitor_t m;lv_mem_monitor(&m);
        for(int i=0;i<=36;i++){
            int angle=270+i*5;
            for(int r=i*100<=36*m.used_pct?25:31;r<35;r++)
                pixel9(38+r*lv_trigo_sin(angle)/32767,55-r*lv_trigo_sin(angle+90)/32767,1);
        }
        hand9(38,55,270+180*m.used_pct/100,22);
        lv_snprintf(s,sizeof s,"%u%%",(unsigned)m.used_pct);number9(77,24,s,m.used_pct<100?2:1,1);
        lv_snprintf(s,sizeof s,"%u",(unsigned)m.free_size);number9(85,50,s,1,1);
    }
    if(screen9==TRACE9){
        unsigned char cells[30];trace_read(cells);
        for(unsigned i=0;i<3;i++)for(unsigned j=0;j<30;j++)
            box9(29+j*3,27+i*16-((cells[j]&(1u<<i))?8:0),2,(cells[j]&(1u<<i))?9:1,1);
    }
    if(screen9==QUEUE9){
        Lab m=lab_read();
        lv_snprintf(s,sizeof s,"%u/9",m.level);number9(98,1,s,1,1);
        unsigned total=m.count+m.failed;
        unsigned pct=total?100*m.failed/total:0;
        box9(4,21,120,8,1);box9(5,22,118,6,0);box9(5,22,118*pct/100,6,1);
        lv_snprintf(s,sizeof s,"%u + %u",m.count,m.failed);number9(4,36,s,1,1);
        lv_snprintf(s,sizeof s,"%u%%",pct);number9(94,36,s,1,1);
        lv_snprintf(s,sizeof s,"%u / %u",m.mean,m.maximum);number9(4,50,s,1,1);
    }
    if(screen9==RESULT9){
        for(unsigned i=0;i<3;i++){
            unsigned m=i==2?3:i,us=(median(elapsed[m])+600)/1200;
            unsigned base=median(elapsed[0]);
            if(!good[m]||!base){number9(100,17+i*16,"E",1,1);continue;}
            lv_snprintf(s,sizeof s,"%u.%02u",us/100,us%100);
            number9(127-7*(int)strlen(s),17+i*16,s,1,1);
            unsigned w=median(elapsed[m])*54/base;
            box9(29,20+i*16,w>54?54:w,7,1);
        }
    }
    lv_obj_invalidate(desk9);
}

static void draw9(lv_event_t *e)
{
    lv_draw_ctx_t *ctx=lv_event_get_draw_ctx(e);
    lv_color_t *buf=ctx->buf;
    int stride=lv_area_get_width(ctx->buf_area);
    const unsigned char *data=lv_event_get_target(e)==pig_layer?scenes[79]:tile9;
    for(int y=ctx->clip_area->y1;y<=ctx->clip_area->y2;y++){
        for(int x=ctx->clip_area->x1;x<=ctx->clip_area->x2;x++){
            if((unsigned)x>=128 || (unsigned)y>=64)continue;
            buf[(y-ctx->buf_area->y1)*stride+x-ctx->buf_area->x1]=
                data[y*16+x/8]&(128u>>(x%8))?lv_color_white():lv_color_black();
        }
    }
}
static void go9(unsigned next)
{
    if(screen9==QUEUE9 && next!=QUEUE9)load_set(0);
    screen9=next;last9=up;transition9=0;pause9=0;animFrame9=0;
    show(desk9,next!=LEGACY9);
    show(toggle9,next==CTRL9);show(slide9,next==CTRL9);
    if(next==QUEUE9)load_set(1);
    if(next!=LEGACY9)paint9();
}
static void init9(lv_obj_t *scr)
{
    desk9=lv_obj_create(scr);lv_obj_remove_style_all(desk9);
    lv_obj_clear_flag(desk9,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(desk9,128,64);
    lv_obj_add_event_cb(desk9,draw9,LV_EVENT_DRAW_MAIN_END,NULL);
    toggle9=lv_switch_create(desk9);slide9=lv_slider_create(desk9);
    for(int i=0;i<2;i++){
        lv_obj_t *o=i?slide9:toggle9;
        lv_obj_remove_style_all(o);
        lv_obj_set_size(o,i?116:34,i?4:14);
        lv_obj_set_pos(o,i?6:91,i?56:19);
        lv_obj_set_style_border_width(o,1,0);
        lv_obj_set_style_border_color(o,lv_color_white(),0);
        lv_obj_set_style_radius(o,7,0);
        lv_obj_set_style_bg_opa(o,LV_OPA_COVER,LV_PART_KNOB);
        lv_obj_set_style_bg_color(o,lv_color_white(),LV_PART_KNOB);
        lv_obj_set_style_radius(o,7,LV_PART_KNOB);
        lv_obj_set_style_pad_all(o,i?3:-2,LV_PART_KNOB);
        lv_obj_set_style_bg_opa(o,LV_OPA_COVER,LV_PART_INDICATOR);
        lv_obj_set_style_bg_color(o,lv_color_white(),LV_PART_INDICATOR);
    }
    lv_obj_set_style_bg_color(toggle9,lv_color_black(),LV_PART_KNOB|LV_STATE_CHECKED);
    lv_obj_add_state(toggle9,LV_STATE_CHECKED);
    lv_slider_set_value(slide9,65,LV_ANIM_OFF);
    go9(BOOT9);
}
static void tick9(unsigned dt)
{
    clock9=(clock9+dt)%86400000u;
    if(watchOn9)watch9=(watch9+dt)%6000000u;
    if(screen9==LEGACY9){
        if(compare9 && !running){
            compare9=0;
            if(page==SPARSE){enter(MENU);go9(RESULT9);}
        }
        if(backPig9 && page==MENU){backPig9=0;go9(HOME9);}
        return;
    }
    if(screen9==BOOT9 && up>=1200){go9(HOME9);return;}
    if(transition9){
        transition9=dt>=transition9?0:transition9-dt;paint9();return;
    }
    unsigned period=screen9==BOOT9?60:screen9==ART9 && !pause9?120:
        screen9==CLOCK9?1000:screen9==TIMER9 && watchOn9?80:
        screen9==QUEUE9 || screen9==TRACE9 || screen9==MEM9?250:0;
    if(period && up-last9>=period){
        last9=up;animFrame9++;paint9();
    }
}
static void key9(unsigned key)
{
    unsigned next=key==NEXT_PAGE,ok=key==AUTO_MODE;
    if(screen9==BOOT9){go9(HOME9);return;}
    if(key==F1_LONG){
        edit9=0;
        switch(screen9){
        case ART9:go9(GALLERY9);break;
        case CLOCK9:case TIMER9:case CALC9:go9(TOOLS9);break;
        case MEM9:case RESULT9:case TRACE9:case QUEUE9:go9(LAB9);break;
        default:go9(HOME9);break;
        }
        return;
    }
    switch(screen9){
    case HOME9:
        if(!ok){
            from9=app9;app9=(app9+(next?1:5))%6;
            transition9=anim9?150:0;
        }else{
            static const unsigned dest[]={GALLERY9,TOOLS9,LEGACY9,CTRL9,LAB9,SET9};
            go9(dest[app9]);
            if(app9==2){backPig9=1;enter(PIG);}
            return;
        }
        break;
    case GALLERY9:
        if(ok){go9(ART9);return;}
        art9=(art9+(next?1:3))%4;break;
    case ART9:
        if(next)art9=(art9+1)%4;
        else pause9^=1;
        break;
    case TOOLS9:
        if(ok){go9(CLOCK9+tool9);return;}
        tool9=(tool9+(next?1:2))%3;break;
    case CLOCK9:
        if(ok){
            edit9=(edit9+1)%3;
            if(!edit9){clockSet9=1;clock9-=clock9%60000;}
        }else if(edit9){
            unsigned unit=edit9==1?3600000:60000,limit=edit9==1?24:60;
            unsigned field=clock9/unit%limit;
            clock9=clock9-field*unit+((field+(next?1:limit-1))%limit)*unit;
        }
        break;
    case TIMER9:
        if(next){if(watchOn9)lap9=watch9;else lap9=watch9=0;}
        else watchOn9^=1;
        break;
    case CALC9:
        if(ok)calc9(keypad9[pick9]);
        else pick9=(pick9+(next?1:17))%18;
        break;
    case CTRL9:
        if(next)control9^=1;
        else if(control9)lv_slider_set_value(slide9,(lv_slider_get_value(slide9)+5)%105,LV_ANIM_OFF);
        else if(lv_obj_has_state(toggle9,LV_STATE_CHECKED))lv_obj_clear_state(toggle9,LV_STATE_CHECKED);
        else lv_obj_add_state(toggle9,LV_STATE_CHECKED);
        break;
    case LAB9:
        if(!ok){lab9=(lab9+(next?1:5))%6;break;}
        if(lab9==1){go9(TRACE9);return;}
        if(lab9==2){go9(QUEUE9);return;}
        if(lab9==3){go9(MEM9);return;}
        if(lab9==5 && fail_streak)return;
        go9(LEGACY9);
        if(!lab9){compare9=1;enter(SPARSE);}
        else if(lab9==5){
            cursor=TOUR;
            printf("STUDIO81 SUITE start hz=%u packet=%u\n",panel_rate(),STUDIO_PACKET);
            pass_no=1;expected_errors=errors;suite=BENCHMARK;snapshot();enter(PROGRESS);
        }else {cursor=0;enter(MENU);}
        return;
    case QUEUE9:load_set(lab_read().level%9+1);break;
    case SET9:
        if(next)setting9=(setting9+1)%3;
        else if(!setting9){
            unsigned v=contrast9%4+1;
            if(!panel_contrast(v*255/4))contrast9=v;
            else printf("STUDIO9 contrast request failed\n");
        }else if(setting9==1)anim9^=1;
        else {go9(HOME9);return;}
        break;
    default:break;
    }
    paint9();
}
