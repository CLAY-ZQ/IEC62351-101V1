
#ifndef _Parse996Xml_H
#define _Parse996Xml_H

#ifdef __cplusplus
extern "C" {
#endif

#define BAY_NAME_LENGTH   32
#define XML_LINE_BYTES_MAX      2048

typedef struct
{
	char str[BAY_NAME_LENGTH];
} BASIC_STR;


typedef struct
{
	char name[BAY_NAME_LENGTH];
	char type[32];
	int bay_no;
	int DevType;

	int analog_num;   //模拟量 UABC,IABC
	unsigned short int *analog_typeid;
	BASIC_STR          *analog_desc;
	unsigned short int *analog_channel;      // AD通道号  Ua,Ub,Uc,3U0 或 Ia,Ib,Ic,3I0 或不带零序的电压、电流
	unsigned short int *analog_rec_chnl;     // 录波通道号
	int                *analog_Amp_adj;             //幅值校正系数
	int                *analog_P_adj;               //电流的相角校正系数P
	int                *analog_Q_adj;               //电流的相角校正系数Q
	int                 *analog_dir;      //方向2016.1.14

	int binary_num;     //开关量
	BASIC_STR          *binary_desc;
	unsigned short int *binary_channel;
	unsigned short int *relay_act;
    unsigned short int *recd_cntr; //开入启动控制定值 0～5，0=不起动（缺省），  1 =变位起动（0 ->1 或1 ->0 ）   2=上升沿起动（0 ->1）  3 =下降沿起动（1 ->0） 4 = 0状态起动 5=1状态起动


	int setting_num;	//启动定值Settings
	unsigned short int *setting_typeid;
	BASIC_STR          *setting_desc;
	float              *setting_value;
	float              *setting_min;
	float              *setting_max;
	float              *setting_step;
	BASIC_STR          *setting_unit;
	unsigned short int *setting_enable;


    int  parameter_num;    //参数Parameters
	BASIC_STR          *parameter_desc;
	float              *parameter_value;
	BASIC_STR          *parameter_unit;


	int relation_num;  //匹配关系Relations
	unsigned short int *relation_bayno;


} XML996_COMPONENT;

//config
typedef struct
{
	int config_num;
	BASIC_STR *config_desc;
	BASIC_STR *config_value;
} XML996_CONFIG;


//SLOT插槽所插板卡
typedef struct
{
	int slot_num;
	unsigned short int *slot_value;
	BASIC_STR *banKa_type;
} XML996_SLOT;


//板卡电压等级（NR1525,NR1502等）
typedef struct
{
	int slot_num;
	unsigned short int *slot_value;
	unsigned short int *board_vol;
} XML996_BOARD;

//开出配置
typedef struct
{
	int bin_num;
	BASIC_STR *fixed_desc;
	BASIC_STR *user_desc;
	unsigned short int *cls_time_ms;
} XML996_BOUT;

//configs中的变量
extern char xml996_file_version[];   //   程序版本号
extern char xml996_update_time[];   //xml生成时间
extern char xml996_region_name[];  // 地区名
extern char xml996_station_name[]; //站名
extern int xml996_station_addr;   //厂站地址
extern char xml996_dev_name[];   //装置名称
extern char xml996_dev_type[];  //装置型号
extern char xml996_protocol[];  //协议
extern int xml996_device_addr;   //装置地址
extern int xml996_analog_capability; //模拟量总路数
extern int xml996_normal_binary_capability; //开入量总路数
extern int xml996_goose_binary_capability; //GOOSE开入量总路数
extern unsigned int xml996_ethernet_ip;    // 装置网口IP
extern unsigned int xml996_ethernet_mask;   //  装置子网掩码
extern unsigned int xml996_gateway_net103;  //103网
extern int xml996_sample_rate;   //  采样率
extern unsigned int xml996_ip_lan3;   //  装置C网口IP
extern unsigned int xml996_mask_lan3;   //  装置C子网掩码

extern unsigned int xml996_ip_lan4;   						//装置D网口IP
extern unsigned int xml996_mask_lan4;             //装置D子网掩码
extern unsigned int xml996_dst_net1;              	//路由1目标网段
extern unsigned int xml996_dst_mask1;							//路由1子网掩码  
extern unsigned int xml996_dst_gate1;							//路由1本侧网关
extern unsigned int xml996_dst_net2;              	//路由2目标网段
extern unsigned int xml996_dst_mask2;							//路由2子网掩码  
extern unsigned int xml996_dst_gate2;							//路由2本侧网关
extern unsigned int xml996_dst_net3;              	//路由3目标网段
extern unsigned int xml996_dst_mask3;							//路由3子网掩码  
extern unsigned int xml996_dst_gate3;							//路由3本侧网关
extern unsigned int xml996_dst_net4;              	//路由4目标网段
extern unsigned int xml996_dst_mask4;							//路由4子网掩码  
extern unsigned int xml996_dst_gate4;							//路由4本侧网关

extern int xml996_prefault_time;        //故障前录波长度ms
extern int xml996_postfault_time;       //故障后录波长度ms
extern unsigned long xml996_maxrecord_time;       //最大录波长度ms
extern int xml996_rmsrecord_enable;     //
extern int xml996_power_freq;
extern int xml996_continous_record_time;    //


//取消未用的变量
//extern char config_path[]; //config file路径
//extern int FunctionEnable;   //  总功能投入
//extern int std_time_src;   //    标准时钟源0=PPS，1=IRIG_B
//extern int comtrade_base;   //  录波模拟量基准侧 0=1次侧值，1=2次侧值
//extern int rmt_modify_set;   //     远方修改定值使能 0=选择Iec103，1=选择61850
//extern int rmt_ctrl_goose;   //  远方控制goose使能
//extern int goose_neta_ena;   //   GOOSE_A网投入
//extern int goose_netb_ena;   //   GOOSE_B网投入
//extern int language_select;   //   语言选择0=中文  1=英文
//extern int system_frequency;   //   电力系统频率类型0=50Hz，1=60Hz

extern const char *xm996_component_type[];

extern int xml996_component_num;
extern XML996_COMPONENT *xml996_component;
extern XML996_CONFIG    *xml996_config;
extern XML996_SLOT      *xml996_slot;
extern XML996_BOARD     *xml996_board;
extern XML996_BOUT      *xml996_bout;

extern int xml996_unit_ana_num;  //每单元的模拟量数目 3=A,B,C  4=A,B,C,0
extern int xml996_unit_kind_num; //单元类型数目
extern int xml996_err_code;  //错误代码，每一位代表一种错误

//位定义
#define	DBIT0  0x0001
#define	DBIT1  0x0002
#define	DBIT2  0x0004
#define	DBIT3  0x0008
#define	DBIT4  0x0010
#define	DBIT5  0x0020
#define	DBIT6  0x0040
#define	DBIT7  0x0080
#define	DBIT8  0x0100
#define	DBIT9  0x0200
#define	DBIT10 0x0400
#define	DBIT11 0x0800
#define	DBIT12 0x1000
#define	DBIT13 0x2000
#define	DBIT14 0x4000
#define	DBIT15 0x8000
#define	DBIT16 0x10000

//错误类型定义
#define dErr_InputPara   		        DBIT0  //The inputted parameter type or number is wrong! 输入参数的数量或类型错误！
#define dErr_ReadXMLfile                DBIT1  //fopen file device.xml failed！ 打开文件device.xml失败！
#define dErr_ParseXML   		        DBIT2  //parse device.xml failed! 解析device.xml文件失败！
#define dErr_CallocXml996_component     DBIT3  //xml996_component calloc failed 分配元件内存失败！

#define dErr_invalidXMLfile             DBIT4  //this XML file is invalid!   XML文件格式无效！
#define dErr_parseConfigs               DBIT5  //parse Configs  failed!  解析Configs失败！
#define dErr_parseOneComponent          DBIT6  //parse Component failed！ 解析Component失败！
#define dErr_parseAnalogs               DBIT7  //parse Analogs failed！   解析Analogs失败！

#define dErr_parseBinaries              DBIT8  //parse Binaries failed！   解析Binaries失败！
#define dErr_parseParameters            DBIT9  //parse Parameters failed！   解析Parameters失败！
#define dErr_parseSettings              DBIT10  //parse Settings failed！   解析Settings失败！
#define dErr_parseRelations             DBIT11  //parse Relations failed！   解析Relations失败！

#define dErr_parseSlots   		        DBIT12  //parse Slots   failed!     解析Slots失败！
#define dErr_OpenFileConfig             DBIT13  //Create file config.txt failed! 创建文件config.txt失败！
#define dErr_OpenFileLCDcfg             DBIT14  //Create file LCDconfig.txt failed! 创建文件LCDconfig.txt失败！
#define dErr_parseBoardVol              DBIT15  //parse BoardVolClasses  failed!     解析BoardVolClasses失败！
#define dErr_parseBouts                 DBIT16  //parse BinOuts  failed!     解析BOs失败！

extern int parse996Xml(char *file_name);    //解析XML的入口函数
extern int explainConfig();                //将config的数组信息翻译成变量格式，便于王亮使用
extern int formVoltRelation();         //通过电流的relation bay_no,形成电压的relation bay_no
extern int free996Var(void);                //释放动态分配内存函数
extern int display996Xml();

#ifdef __cplusplus
}
#endif

#endif /* _Parse996Xml_H */


