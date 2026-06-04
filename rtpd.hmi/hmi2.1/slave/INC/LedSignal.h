
#ifndef _LEDSIGNAL_H
#define _LEDSIGNAL_H

#define LED_DEL_ALL 0x1         // 由于slave置删除逻辑或者LED接口版本变化造成的删除逻辑

typedef struct 
{
    #include "BaseComponent.h"
    
    Uint8 *p_led_reset;
    REFPARAMETER *refer_table;
    Uint8 **input_signals;
    Uint8 *p_led_hold_value;
    Uint8 *p_led_color_value;
    Uint32 output[2];
    Uint8  single_led[64];
    
    Uint32 *p_sram_value;// 指向SRAM中LedHold.dat文件的指针
    Uint8 led_reset_old;

    Uint8 need_clear_led_flag;
    Uint32 crc_led;
    
    // FN LED
    REFPARAMETER *fn_refer_table;
    Uint8 **input_fn_signals;
    Uint32 *hold_without_addr_value;
    Uint32 fnoutput[2];
    Uint32 *p_sram_fn_value;
    Uint8 need_clear_fn_led_flag;
    Uint32 crc_fn_led;
}LEDSIGNAL;

extern Uint8 sram_clear_flag;

extern LEDSIGNAL *newLedSignal(Component *Parent,const char *Name);
extern int initLedSignal(LEDSIGNAL *dp);
extern void runLedSignal(LEDSIGNAL *dp);
extern void clearLedHold(LEDSIGNAL *dp);

#endif
