#ifndef BEARPI_PANEL_H
#define BEARPI_PANEL_H
#ifndef STUDIO_PACKET
#define STUDIO_PACKET 32U
#endif
#ifndef STUDIO_RATE
#define STUDIO_RATE 400000U
#endif
unsigned panel_contrast(unsigned value);
unsigned panel_rate(void);
unsigned int panel_recover(void);
unsigned int panel_init(void);
unsigned int panel_write(unsigned page, unsigned left, unsigned right, const unsigned char *pixels);
unsigned ui_wait_ms(void);
void ui_init(void);
void ui_step(unsigned int elapsed_ms);
#endif
