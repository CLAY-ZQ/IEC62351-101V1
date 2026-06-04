/* +--------------------------------------------------------------------------+
 * |   FILE  NAME             :  Thread.h                                     |
 * |                                                                          |
 * |   PRINCIPAL AUTHOR       :  UAPC Group ,Nari                             |
 * |                                                                          |
 * |   SUBSYSTEM NAME         :  UAPC                                         |
 * |                                                                          |
 * |   MODULE NAME            :  Slave of PPC Board                           |
 * |                                                                          |
 * |   LANGUAGE               :  C                                            |
 * |                                                                          |
 * |   TARGET ENVIRONMENT     :  ANY                                          |
 * |                                                                          |
 * |   AUTHOR                 :  Zhangshaobo                                  |
 * |                                                                          |
 * |   DATE OF FIRST RELEASE  :  2006/01/16                                   |
 * |                                                                          |
 * |   DESCRIPTION            :  general structure, macro and constant        |
 * |                             definitions and interface for other modules  |
 * |                                                                          |
 * |                                                                          |
 * +--------------------------------------------------------------------------+
 *
 *     CHANGE RECORD :
 * +--------------------------------------------------------------------------+
 * |   VERSION       |        DATE          |         DESCRIPTION OF          |
 * |                 |                      |             CHANGE              |
 * +-----------------|----------------------|---------------------------------+
 * |       0.94      |     2006/01/16       | original is created.            |
 * +--------------------------------------------------------------------------+
 */

#ifndef __INC_THREAD_H
#define __INC_THREAD_H

#ifdef __cplusplus
extern "C" {
#endif

extern int setMainThreadAttr(int priority);
extern int newThread(unsigned char policy,int priority,void *thread_func,void *param);
extern int newRtThread(void *thread_func,void *param);

#ifdef __cplusplus
}
#endif
#endif  //__INC_THREAD_H

