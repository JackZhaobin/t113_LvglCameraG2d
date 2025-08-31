/*
 * App.h
 *
 *  Created on: 2024年12月27日
 *      Author: 86150
 */

#ifndef INCLUDE_APP_H_
#define INCLUDE_APP_H_


#include "Global.h"
#include "G2dModule.h"
#include "DvpCameraModule.h"
#include "UsbCameraModule.h"
#include "MbxMsgModule.h"
#include "TconEncoderModule.h"
#include "VideoSyncModule.h"

/*
 *
 */
typedef struct _tagSysRunParamObj{



	G2dParamObj          mG2dParam;
	//G2dCtrlHandle        hG2dCtrl[MAX_G2D_NUM];
	G2dCtrlHandle        hG2dCtrl;
	DvpCameraParamHandle hDvpCameraParam;
	UsbCameraHandle      hUsbCamera;

	MbxVideoHandle       hMbxVideo;
	MbxEncoderHandle     hMbxEncoder;
	EncoderTconHandle    hEncoderTcon;


	pthread_mutex_t        lock_g2d;
	pthread_mutex_t        lock_tcon;
	sem_t                  sem;

	/*add new*/
	VideoSyncHandle        hVideoSync;

}SysRunParamObj, *SysRunParamHandle;


/*
 *
 */
SysRunParamHandle SystemCreate();


/*
 *
 */
void SystemDestroy(SysRunParamHandle hSysRunParam);

#endif /* INCLUDE_APP_H_ */
