/*
 * @Author: clay
 * @Date: 2025-07-01 17:14:57
 * @LastEditors: clay
 * @LastEditTime: 2026-03-03 21:28:10
 * @FilePath: \IEC101_IEC62351-2025年10月20日174656\rtpd.hmi\hmi2.1\com_app\FuncNorm.h
 * @Description: 
 * 
 * Copyright (c) 2026 by ${git_name_email}, All Rights Reserved. 
 */
#ifndef _FUNC_NORM_
#define _FUNC_NORM_

extern void printf_CharArray(char *buff,int num,int dir,int idx);
extern unsigned char getCheckSum(unsigned char *buff,int num);

// 判断文件状态 如果存在，赋予文件可读写权限
// ret: -1 不存在 0：文件 1：目录
extern int checkFileState(char *name);
extern int getFileNumOfDir(char *pathname);

extern int limitFileNumByDay(char *path,int day_num);
extern int limitFileNumByNum(char *path,int max_num);

extern unsigned short getMsgCRC(char *MODBUS_CRC16_start,int MODBUS_CRC16_bytes);
extern unsigned short getMsgCRC_REV(char *MODBUS_CRC16_start,int MODBUS_CRC16_bytes);

extern int MakeReadCmd_Modbus(unsigned char *cmd,unsigned char slaver_addr,unsigned char ctrl,unsigned short start_addr,unsigned short read_num);
extern int MakeWriteCmd_Modbus(unsigned char *cmd,unsigned char slaver_addr,unsigned char ctrl,unsigned short start_addr,unsigned short write_num,unsigned short *buff);
extern int MakeWriteOneCmd_Modbus(unsigned char *cmd,unsigned char slaver_addr,unsigned char ctrl,unsigned short start_addr,unsigned short write_val);
extern void getSysTime(OBJ_TIME *sys_time);

extern void convertIPtoUINT32(char *ip,UINT32 *val);                        //字符串IP地址转换为UINT32网络字节顺序IP地址
extern void convertUINT32toIP(char *ip,UINT32 *val);                        //UINT32网络字节顺序IP地址转换为字符串IP地址

extern ENUM_DT getDTbyType(char *type_name);
extern int calVarLen(ENUM_DT type,void *vals,int vals_len);
extern unsigned char cntDlyExt_I(unsigned char inflag, int *counter, int dly_set,int ext_set,int step);

extern void convertObjTimeToSqliteTimestamp(char *timestamp,OBJ_TIME *tm);
extern void convertSqliteTimestampToObjTime(char *timestamp,OBJ_TIME *tm);

/**
 * @brief 将十六进制字节数组转换为带空格分隔的十六进制字符串
 * @param hex_data 输入的十六进制字节数组
 * @param hex_len  字节数组的长度
 * @param out_str  输出字符串缓冲区（需提前分配足够空间）
 * @param out_len  输出缓冲区的最大长度
 * @return 成功返回0，失败返回-1
 */
extern int hex_to_string(const unsigned char *hex_data, int hex_len, char *out_str, int out_len);

extern int needtoNewFile(char *filename);
#endif // _FUNC_NORM_
