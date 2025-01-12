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


typedef struct _tagSysRunParamObj{



	G2dCtrlHandle        hG2dCtrl[MAX_G2D_NUM];
	DvpCameraParamHandle hDvpCameraParam;
	UsbCameraHandle      hUsbCamera;

}SysRunParamObj, *SysRunParamHandle;


/*
 *
 */
SysRunParamHandle SystemInit();


/*
 *
 */
void SystemDeInit(SysRunParamHandle hSysRunParam);

#endif /* INCLUDE_APP_H_ */
