
#ifndef	__INCSIGNALDEFH
#define __INCSIGNALDEFH

#ifdef __cplusplus
extern "C" {
#endif	

#if CPU_TYPE==MPC5200
typedef struct
{
	Uint32 addr;
}SIG_ITEM;

typedef struct
{
    int max_num;
    int item_num;
    int item_size;
    int index_size;
    int type;
    int reserved;
    SIG_ITEM item[1];
}SIGT;

extern SIGT *filter_sigt;
#endif

typedef struct quality
{
	unsigned short  send_cnt;
	unsigned short  last_value;
	void           *q_addr;
	struct quality *next;
}SIGNAL_QUALITY;

extern SIGNAL_QUALITY *signal_quality_list;

typedef struct
{
    char desc_cn[NAME_STRING_LEN];
    char desc_en[NAME_STRING_LEN];
    char unit[8];
    char format[8];
    Uint8 show_attr;
    Uint8 type;				// BIT[7:4]:保留; BIT[3:0]:type
    Uint8 info;				// BIT[7:6]:保留; BIT[5:3]:level; BIT[2]:is_unsigned; BIT[1]:reserved; BIT[0]:is_dps
    Uint8 reserved;
    float32 min;
    float32 max;
    float32 norm;
    float32 prm;
}SIGNAL_DESC;

extern int  defineComponent(Component *self);
extern int  defineSignalIn(Component *self, void **signal, const char *desc);
extern int  defineSignalSTRIn(Component *self, void **signal, const char *desc, int size);
extern int  defineSignalOut(Component *self, void *signal, const char *desc);
extern int  defineConstSignalOut(Component *self, void *signal, const char *desc);
extern int  defineSignalSTROut(Component *self, void *signal, const char *desc, int size);
extern int  defineSignalOutWithQuality(Component *self, void *signal, void *quality, const char *desc);
extern int  defineSignalDesc(void *signal_addr, SIGNAL_DESC *desc); // 注册信号的描述
extern int  defineSignalQuality(void *signal, void *quality);		// 以信号和品质的变量地址建立绑定关系
extern int  bindSignalQuality(char *out_var_name, char *q_var_name);// 以信号和品质的变量名称建立绑定关系
extern int  registerSignalLink(char *out_var_name, char *in_var_name);
extern int  linkSignalOutWithPtr(Component *self, void *out, char *ext_var_name);
extern int  linkSignalInWithPtr(Component *self, void **in, char *ext_var_name);
extern int  linkSignalInOfWaveWithPtr(Component *self, void **in, char *ext_var_name);
extern int  defineParameter(Component *self, void *parameter, const char *desc);
extern int  defineParameterWithCallback(Component *self, void *parameter, const char *desc, int (*pfunc)(void*), void *arg);
extern int  defineGooseTest(char *ref_name, char *data_type, char *var_name, Uint8 block_no, Uint16 fcda_no);
extern int  getSimpleSignalDesc(char *signal_name, SIGNAL_DESC *desc);
extern Uint32 getVarIndex(void *var_addr);

#ifdef __cplusplus
}
#endif
#endif
