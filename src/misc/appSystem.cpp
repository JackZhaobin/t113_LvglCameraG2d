/*
 * appSystem.cpp
 *
 *  Created on: 2025年1月5日
 *      Author: 86150
 */

#include "App.h"



SysRunParamHandle SystemCreate()
{

	SysRunParamHandle hSysRunParam = NULL;

	hSysRunParam = (SysRunParamHandle)malloc(sizeof(SysRunParamObj));
	if(hSysRunParam == NULL)
	{
		dzlog_error("malloc hSysRunParam failed!");
	}
	memset(hSysRunParam, 0, sizeof(SysRunParamObj));

	// for(int i = 0; i < MAX_G2D_NUM; i++)
	// {
	// 	hSysRunParam->hG2dCtrl[i] = G2dCtrlCreate();
	// }


	hSysRunParam->hG2dCtrl = G2dCtrlCreate();


	hSysRunParam->hUsbCamera = UsbCameraCreate();
	hSysRunParam->hMbxVideo  = VideoMsgBufCreate(MBX_VIDEO_MSG_NUM);


	return hSysRunParam;
}


void SystemDestroy(SysRunParamHandle hSysRunParam)
{

	if(hSysRunParam != NULL)
	{
		// for(int i = 0; i < MAX_G2D_NUM; i++)
		// {
		// 	G2dCtrlDestroy(hSysRunParam->hG2dCtrl[i]);
		// }
		G2dCtrlDestroy(hSysRunParam->hG2dCtrl);
		UsbCameraDestroy(hSysRunParam->hUsbCamera);
	}


}
