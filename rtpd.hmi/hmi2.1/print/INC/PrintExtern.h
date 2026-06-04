
#ifndef _PrintExtern_H
#define _PrintExtern_H

#define PRINT_FIFO       "/dev/print_fifo"

#define PRINT_FIFO_START_FLAG         0xEB
#define PRINT_FIFO_END_FLAG           0x90

// 打印命令FIFO接口
union _PRINT_FIFO_CMD
{
    Uint8 buf[256];
    struct
    {
        Uint8 start_flag;
        Uint8 nop1;
        char print_cmd_str[64];
        Uint16 print_para_num;
        Uint16 print_para_val[31];
        Uint8 print_para_num2;
        Uint8 print_para_val2[31];
        Uint8 nop2[92];
        Uint8 check_sum;             // 不包含start_flag与end_flag其他所有内容的和
        Uint8 end_flag;
    }data;
} __attribute__((packed));

typedef union _PRINT_FIFO_CMD PRINT_FIFO_CMD;


#endif /* _PrintExtern_H */

