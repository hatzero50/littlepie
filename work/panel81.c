/* Independent I2C transaction recorder. */
#include <stdint.h>
#include <assert.h>
typedef uint32_t hi_u32;
typedef uint8_t hi_u8;
typedef struct {hi_u8 *send_buf; hi_u32 send_len;} hi_i2c_data;
enum {HI_IO_NAME_GPIO_9,HI_IO_FUNC_GPIO_9_I2C0_SCL,HI_IO_NAME_GPIO_10,HI_IO_FUNC_GPIO_10_I2C0_SDA,HI_I2C_IDX_0};
#define hi_io_set_func(a,b) 0
#define hi_sleep(a) ((void)0)
static unsigned hz,slow_only,deny,fail_at,packets,cursor;
static hi_u32 hi_i2c_init(int id,unsigned v){assert(id==HI_I2C_IDX_0 && v==100000);hz=v;return 0;}
static hi_u32 hi_i2c_set_baudrate(int id,unsigned v){
    assert(id==HI_I2C_IDX_0 && (v==100000 || v==400000));
    if(deny && v==400000)return 1;
    hz=v;
    return 0;
}
static hi_u32 hi_i2c_write(int id,int address,const hi_i2c_data *d){
    assert(id==HI_I2C_IDX_0);
    if(address!=0x78 || (slow_only && hz>100000))return 99;
    if(d->send_buf[0]==0x40){
        assert(d->send_len>=2 && d->send_len<=33);
        if(++packets==fail_at)return 7;
        for(unsigned i=1;i<d->send_len;i++)assert(d->send_buf[i]==cursor++);
    }
    return 0;
}
#include "../studio8_oled/panel.c"
int main(void){
    unsigned char pixels[128];
    for(unsigned i=0;i<128;i++)pixels[i]=(unsigned char)i;
    assert(!panel_init() && panel_rate()==400000 && hz==400000);
    for(unsigned n=1;n<=128;n++){
        packets=0;cursor=128-n;
        assert(!panel_write(7,128-n,127,pixels));
        assert(cursor==128 && packets==(n+31)/32);
    }
    packets=cursor=0;fail_at=2;
    assert(panel_write(0,0,127,pixels)==7 && packets==2);
    assert(!panel_recover() && panel_rate()==100000 && hz==100000);
    slow_only=1;assert(!panel_init() && panel_rate()==100000 && hz==100000);
    deny=1;assert(!panel_init() && panel_rate()==100000 && hz==100000);
    puts("PASS packet sizes 1..128, data failure, fallback and rejected speed");
}
