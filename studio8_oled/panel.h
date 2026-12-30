#ifndef BEARPI_PANEL_H
#define BEARPI_PANEL_H
unsigned int panel_recover(void);
unsigned int panel_init(void);
unsigned int panel_write(unsigned page, unsigned left, unsigned right, const unsigned char *pixels);
unsigned ui_wait_ms(void);
void ui_init(void);
void ui_step(unsigned int elapsed_ms);
#endif
