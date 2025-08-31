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

	/*获取json文件配置参数*/
	GetG2dConfigParam(&hSysRunParam->mG2dParam);

	/**/
	hSysRunParam->hG2dCtrl = G2dCtrlCreate();

	hSysRunParam->hUsbCamera  = UsbCameraCreate();

	/**/
	hSysRunParam->hMbxVideo   = VideoMsgBufCreate(MBX_VIDEO_MSG_NUM);
	//hSysRunParam->hMbxEncoder = EncoderMsgBufCreate(MBX_ENCODER_MSG_NUM);

	sem_init(&hSysRunParam->sem, 0, 0);  
	pthread_mutex_init(&(hSysRunParam->lock_g2d), NULL);
	pthread_mutex_init(&(hSysRunParam->lock_tcon), NULL);

	hSysRunParam->hVideoSync = VideoSyncCreate();
	if(hSysRunParam->hVideoSync ==NULL)
	{
		dzlog_error("malloc hVideoSync failed!");
		return NULL;
	}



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
		VideoSyncDestroy(hSysRunParam->hVideoSync);
	}


}
