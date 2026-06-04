/* +--------------------------------------------------------------------------+
 * |   FILE  NAME             :  Setting.h                                    |
 * |                                                                          |
 * |   PRINCIPAL AUTHOR       :  UAPC Group ,Nari                             |
 * |                                                                          |
 * |   SUBSYSTEM NAME         :  UAPC                                         |
 * |                                                                          |
 * |   MODULE NAME            :  Slave part of board communication            |
 * |                                                                          |
 * |   LANGUAGE               :  C                                            |
 * |                                                                          |
 * |   TARGET ENVIRONMENT     :  ANY                                          |
 * |                                                                          |
 * |   DATE OF FIRST RELEASE  :  2005/12/19                                   |
 * |                                                                          |
 * |   DESCRIPTION            :  general structure, macro and constant        |
 * |                             definitions                                  |
 * |                                                                          |
 * +--------------------------------------------------------------------------+
 *
 *     CHANGE RECORD :
 * +--------------------------------------------------------------------------+
 * |   VERSION       |        DATE          |         DESCRIPTION OF          |
 * |                 |                      |             CHANGE              |
 * +-----------------|----------------------|---------------------------------+
 * |       0.94      |     2006/01/10       | original is created.            |
 * +--------------------------------------------------------------------------+
 * |                 |                      |                                 |
 * |                 |                      |                                 |
 * |                 |                      |                                 |
 * +--------------------------------------------------------------------------+
 */
#ifndef __INC_SETTING_H
#define	__INC_SETTING_H

#ifdef __cplusplus
extern "C" {
#endif

#include "desc.h"

typedef struct
{
	unsigned char type;
	union
	{
		double f_value;
		char   s_value[32];		// Ö§³Ö15¸öºº×Ö´æ´¢
	}value;
}VALUE;

typedef struct
{
	int grp;
	int section;
	int inf;
}SETTING;

typedef struct other_ppc_setting
{
	VALUE   value;
	SETTING setting;
	char    name[NAME_STRING_LEN];
	double  multi_value[SECTION_NUM];
	struct  other_ppc_setting *next;
}OTHER_PPC_SETTING;

extern SETTING *getSettingInfoByName(char *var_name);
extern SETTINGRPS *getDeviceSettingGrpInfo();
extern DESCRIPTION *getDeviceSettingDesc(int grp,int section, int no);
extern VALUE *getDeviceSettingValue(int grp,int section, int no);
extern VALUE *setDeviceSettingValue(int grp,int section,int no, VALUE *value);
extern int saveSettingValue(int save);
extern int setDeviceSectionNo(int ld,int new_section);
extern LIST_ITEM *getDeviceSettingList(int list_no);
extern double *getDeviceSettingValuePtr(int grp,int section,int no);
extern VALUE_NODE *getDeviceSettingValueNode(int grp,int no);
extern ITEM *getSettingItemByName(char *name);
extern void setIedName(char *setting_name, char *ied_name);
extern void setIedCrc(char *device_crc, char *station_crc, char *cid_ver);//max len = 12,12,8

extern void setDeviceDev(char *dev_name);

#ifdef __cplusplus
}
#endif
#endif
