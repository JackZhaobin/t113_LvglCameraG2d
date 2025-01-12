/*
 * RunUsbCameraThrd.cpp
 *
 *  Created on: 2025年1月5日
 *      Author: 86150
 */
#include "Global.h"
#include "UsbCameraModule.h"
#include "App.h"

/*
 *
 */
void __stdcall DeviceCallBack(LONG handle, USB_FRAME_INFO *pFrameInfo, void* pUser)
{

	 dzlog_info("DeviceCallBackLocal:handle[%d], StreamType[%d], FrameLen[%d], RealFrameRate[%d]\n",
	        handle, pFrameInfo->dwStreamType, pFrameInfo->dwBufSize, pFrameInfo->dwFrameRate);


	 /*For test*/
	 writeFile("test.dat", pFrameInfo->pBuf, pFrameInfo->dwBufSize);
}

/*
 *
 */
void *RunUsbCameraThrdFxn(void *arg)
{

	SysRunParamHandle      hSysRunParam = (SysRunParamHandle)arg;



	/*
	 *
	 */
	while(1)
	{


	}
}
