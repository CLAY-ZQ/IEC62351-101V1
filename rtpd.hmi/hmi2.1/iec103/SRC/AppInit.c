
/***************************AppInit.c*******************************
*                                                                  *
*    This file is to provide interface to initilize the application*
*Compoents, and init some system variable which needed to be set by*
*Application                                                       *
*                                                                  *
********************************************************************/

#include "uapcslave.h"
#include "Iec103.h"
#include "version.h"

IEC103 *pIec103;

int appNewComponent()
{
    //this board, the first htm create interrupt signal      
    //at least and at most ,one master
    setHtmInterruptMode(1,1);
    
#ifdef R213_Q16BITS
    printf("comm103 Q16Bits version %s at %s %s\n",version_info.version,version_info.date,version_info.time);
#else
    printf("comm103 version %s at %s %s\n",version_info.version,version_info.date,version_info.time);
#endif
    
    pIec103 = newIec103(NULL,comp_config->item[0].instance);
    if(pIec103 == NULL)
    {
        printf("Load comm103 failed!\n");
        return -1;
    }
    else
        printf("Load comm103 success!\n");
    
    defineSignalOut((Component *)pIec103,(void *)&version,"version type=l level=4");
	defineSignalOut((Component *)pIec103,(void *)&lib_version,"lib_version type=l level=4");
    return 0;
}

int appInitComponent()
{
    /*Init component*/
    //printf("initIec103 start\n");
    if(initIec103(pIec103) < 0)
    {
        printf("Initialize comm103 failed!\n");
        return -1;
    }
    else
        printf("Initialize comm103 success!\n");
    
    return 0;
}
