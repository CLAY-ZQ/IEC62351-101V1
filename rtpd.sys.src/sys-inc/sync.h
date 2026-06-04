
#ifndef	__INC_SYNC_H
#define __INC_SYNC_H

#ifdef __cplusplus
extern "C" {
#endif	

#if CPU_TYPE == MPC5200
extern Uint32 tics_per_pps;
extern Uint32 current_pps_tics;
extern void  getLocalMs(void);
extern void  getPpsTicsFromFrameTics(Uint32 tics);
#else
extern Uint32 sync_tic;
extern Uint32 nr_of_sync;
extern Uint32 prev_nr_of_sync;
extern int32  off_sync_cnt;
extern int32  off_sync_cnt_limit;
extern Uint8  latched_pps;
extern Uint8  latched_pps_cnt;
extern void checkPPS(void);				// xdf add 061028
#endif

extern Uint8  sync_ok;
extern Uint16 local_ms;
extern Uint32 local_us;
extern Uint32 utc_sec;
extern Uint16 utc_ms;

extern void syncInit(void);
extern void syncIrq(void);
extern void recvSyncTime(unsigned char source,int len,char *data);

#ifdef __cplusplus
}
#endif

#endif 
