/* Host-only check. Enumerate every cut set independently of the firmware DP. */
#include "../studio8_oled/ui.c"
#include <assert.h>
#include <limits.h>
unsigned panel_contrast(unsigned value){return value>255;}
unsigned panel_rate(void){return STUDIO_RATE;}
unsigned panel_recover(void){return 0;}
static Lab sim={1,0,50,12,47,94,38};
Lab lab_read(void){return sim;}
void load_set(unsigned n){sim.level=n;}
void trace_read(unsigned char *out){for(int i=0;i<30;i++)out[i]=(i%4?3:2)|(i==12?4:0);}
static unsigned measured,leaves,colset[16],count,best;
static unsigned char actual[128];
uint32_t clock_us(void){return 0;}
unsigned queue_failures(void){return 0;}
int task_view(unsigned i,TaskView *o){(void)i;(void)o;return 0;}
unsigned panel_write(unsigned p,unsigned l,unsigned r,const unsigned char *src){
    assert(!p && l<=r && r<128);
    memcpy(actual+l,src+l,r-l+1);
    measured+=5;
    while(l<=r){unsigned chunk=r-l+1;if(chunk>STUDIO_PACKET)chunk=STUDIO_PACKET;measured+=2+chunk;l+=chunk;}
    return 0;
}
static void enumerate(unsigned i,unsigned sum){
    if(i==count){leaves++;if(sum<best)best=sum;return;}
    for(unsigned j=i;j<count;j++){
        unsigned len=colset[j]-colset[i]+1;
        enumerate(j+1,sum+5+len+2*(1+(len-1)/STUDIO_PACKET));
    }
}
int main(void){
    const unsigned positions[]={0,1,7,8,15,16,17,31,32,47,63,64,79,96,126,127};
    for(unsigned mask=0;mask<65536;mask++){
        measured=count=0;best=UINT_MAX;
        for(unsigned i=0;i<16;i++)if(mask&(1u<<i)){
            unsigned x=positions[i];colset[count++]=x;frame[0][x]^=1;mark(0,x);
        }
        enumerate(0,0);commit();
        assert(measured==best && memcmp(actual,frame[0],128)==0);
    }
    unsigned adapt=transitions;
    printf("adaptive candidates=%u\n",adapt);
    transitions=0;mode=SPLIT;
    for(unsigned mask=0;mask<65536;mask++){
        for(unsigned i=0;i<16;i++)if(mask&(1u<<i))mark(0,positions[i]);
        commit();
    }
    printf("baseline candidates=%u\n",transitions);
    printf("PASS masks=65536 partitions=%u cost_mismatch=0 frame_mismatch=0\n",leaves);
    return 0;
}
