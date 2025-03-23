/*
 * RunDvpCameraThrd.cpp
 *
 *  Created on: 2025年1月5日
 *      Author: 86150
 */
#include "Global.h"
#include "App.h"

void *RunDvpCameraThrdFxn(void *arg)
{


	SysRunParamHandle  hSysRunParam = (SysRunParamHandle)arg;

	DvpCameraParamHandle hDvpCameraParam = NULL;
	hDvpCameraParam = DvpCameraInit();
	if(hDvpCameraParam == NULL)
	{
		dzlog_error("DvpCameraInit failed!");
		return NULL;
	}
	else
	{
		dzlog_info("DvpCameraInit success!");
	}


	DvpCameraStreamOn(hDvpCameraParam);
	while(1)
	{
		sleep(1);
	}
}
