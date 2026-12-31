#include "panel.h"
#include <stdio.h>
#include <hi_io.h>
#include <hi_i2c.h>
#include <hi_task.h>

static hi_u32 send_bytes(hi_u8 address, hi_u8 *bytes, hi_u32 size)
{
    hi_i2c_data data = {0};
    data.send_buf = bytes;
    data.send_len = size;
    return hi_i2c_write(HI_I2C_IDX_0, address << 1, &data);
}

static hi_u8 addr;
unsigned panel_contrast(unsigned value)
{
    hi_u8 cmd[]={0,0x81,(hi_u8)value};
    return send_bytes(addr,cmd,sizeof cmd);
}
static unsigned rate=100000U;
unsigned panel_rate(void){return rate;}
static unsigned probe(void);
unsigned int panel_init(void)
{
    hi_u32 rc = hi_io_set_func(HI_IO_NAME_GPIO_9, HI_IO_FUNC_GPIO_9_I2C0_SCL);
    if (!rc) rc = hi_io_set_func(HI_IO_NAME_GPIO_10, HI_IO_FUNC_GPIO_10_I2C0_SDA);
    if (!rc) rc = hi_i2c_init(HI_I2C_IDX_0, rate);
    if (rc) {
        printf("OLED bus init failed 0x%08lx\n", (unsigned long)rc);
        return rc;
    }
    if(STUDIO_RATE!=100000U){
        rc=hi_i2c_set_baudrate(HI_I2C_IDX_0,STUDIO_RATE);
        if(!rc)rate=STUDIO_RATE;
        else printf("STUDIO81 BUS speed rejected rc=%u\n",(unsigned)rc);
    }
    hi_sleep(200);
    rc=probe();
    if(rc && rate!=100000U)return panel_recover();
    printf("STUDIO81 BUS hz=%u packet=%u rc=%u\n",rate,STUDIO_PACKET,(unsigned)rc);
    return rc;
}

unsigned int panel_recover(void)
{
    /* After repeated errors stay at the compatibility rate until reset. */
    if(rate!=100000U){
        hi_u32 rc=hi_i2c_set_baudrate(HI_I2C_IDX_0,100000U);
        if(rc)return rc;
        rate=100000U;
        printf("STUDIO81 BUS fallback hz=%u packet=%u\n",rate,STUDIO_PACKET);
    }
    return probe();
}

static unsigned probe(void)
{
    hi_u32 rc = 1U; /* No display confirmed until a probe succeeds. */
    hi_u8 candidate;
    hi_u8 nop[] = {0x00,0xe3};

    for (candidate = 0x3c; candidate <= 0x3d; ++candidate) {
        rc = send_bytes(candidate,nop,sizeof nop);
        printf("OLED probe 0x%02x result 0x%08lx\n",candidate,(unsigned long)rc);
        if (!rc) break;
    }
    if (rc) return rc;
    hi_u8 init[] = {0,0xae,0xd5,0x80,0xa8,63,0xd3,0,0x40,0x8d,0x14,
                    0x20,2,0xa1,0xc8,0xda,0x12,0x81,0x60,0xd9,0xf1,
                    0xdb,0x40,0xa4,0xa6,0xaf};
    rc = send_bytes(candidate,init,sizeof init);
    if (!rc) addr = candidate;

    return rc;
}

/* Each SSD1306 byte stores eight vertical pixels. */
unsigned int panel_write(unsigned page, unsigned left, unsigned right, const unsigned char *pixels)
{
    if (page>=8 || right>=128 || left>right) return 1;
    hi_u8 pos[] = {0, (hi_u8)(0xb0+page), (hi_u8)(left&15), (hi_u8)(0x10|(left>>4))};
    hi_u32 rc = send_bytes(addr,pos,sizeof pos);
    if(rc){printf("STUDIO81 I2C stage=position rc=0x%08lx\n",(unsigned long)rc);return rc;}
    while (!rc && left<=right) {
        hi_u8 buf[STUDIO_PACKET+1] = {0x40};
        unsigned n = right-left+1;
        if (n>STUDIO_PACKET) n=STUDIO_PACKET;
        for (unsigned i=0;i<n;i++) buf[i+1]=pixels[left+i];
        rc=send_bytes(addr,buf,n+1);
        if(rc)printf("STUDIO81 I2C stage=data rc=0x%08lx\n",(unsigned long)rc);
        left+=n;
    }
    return rc;
}
