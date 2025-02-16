/*
 * UsbCameraModule.c
 *
 *  Created on: 2024年12月27日
 *      Author: 86150
 */
#include <stdio.h>
#include <unistd.h>
#include <iostream>
#include <string.h>
#include <pthread.h>
#include "Global.h"
#include "UsbCameraModule.h"


/*
 *
 */
UsbCameraHandle UsbCameraCreate()
{
	UsbCameraHandle hUsbCamera = NULL;

	hUsbCamera = (UsbCameraHandle)malloc(sizeof(UsbCameraParam));
	if(hUsbCamera == NULL)
	{
		dzlog_error("malloc hUsbCamera Failed!");
	}
	memset(hUsbCamera, 0, sizeof(UsbCameraParam));

	return hUsbCamera;

}


/*
 *
 */
void UsbCameraDestroy(UsbCameraHandle hUsbCamera)
{
	SAFT_FREE(hUsbCamera);
}


/*
 *
 */
int UsbCameraInit(UsbCameraHandle hUsbCamera)
{
	int ret       = 0;

	USB_DEVICE_INFO     m_aDevInfo[MAX_USB_DEV_LEN] = {0};
	int                 m_iDevNum = 0;



	dzlog_info("Usb camera verison: %d", USB_GetSDKVersion());

	ret = USB_Init();
	if (ret <= 0 )
	{
		DWORD dwError = USB_GetLastError();
		dzlog_error("FAILED USB_Init() ErrorCode = [%d], ErrorMsg = [%s]\r\n", dwError, USB_GetErrorMsg(dwError));
		ret = -1;
	}
	else
	{
		dzlog_info("SUCCESS USB_Init()");
	}

	sleep(3);
	m_iDevNum = USB_GetDeviceCount();
	dzlog_info("DeviceCount %d", m_iDevNum);


    if (m_iDevNum <= 0)
	{
    	dzlog_error("FAILED USB_EnumDevices()  DeviceCount %d,  err[%d]", m_iDevNum, USB_GetLastError());
		ret = -2;
		return ret;
	}
	if (USB_EnumDevices(m_iDevNum, &m_aDevInfo[0]))
	{
		dzlog_info("SUCCESS USB_EnumDevices()");
		dzlog_info("dwVID [%x] dwPID [%x]", m_aDevInfo[0].dwVID, m_aDevInfo[0].dwPID);
	}
	else
	{
		dzlog_error("failed USB_EnumDevices() err[%d]", USB_GetLastError());
		ret = -3;
		return ret;
	}

	/*
	 *
	 */
	hUsbCamera->m_iDevNum     = m_iDevNum;
	hUsbCamera->m_aDevInfo[0] = m_aDevInfo[0];


	return ret;
}


/*
 *
 */
int UsbCameraLogin(UsbCameraHandle hUsbCamera)
{
	int  ret = 0;
	char szUserName[MAX_USERNAME_LEN] = { 0 };
	char szPassword[MAX_PASSWORD_LEN] = { 0 };
	USB_DEVICE_INFO struUsbDeviceInfo = { 0 };
	USB_DEVICE_REG_RES struDeviceRegRes = { 0 };



	USB_USER_LOGIN_INFO m_struCurUsbLoginInfo;//要赋值个全局
	int                 m_lUserID;            //要赋值给全局

	struUsbDeviceInfo.dwSize = sizeof(USB_DEVICE_INFO);
	memcpy(&struUsbDeviceInfo, &hUsbCamera->m_aDevInfo[0], sizeof(USB_DEVICE_INFO));

	memset(&m_struCurUsbLoginInfo, 0, sizeof(m_struCurUsbLoginInfo));
	m_struCurUsbLoginInfo.dwSize = sizeof(USB_USER_LOGIN_INFO);
	m_struCurUsbLoginInfo.dwTimeout = 5000;
	m_struCurUsbLoginInfo.dwVID = struUsbDeviceInfo.dwVID;
	m_struCurUsbLoginInfo.dwPID = struUsbDeviceInfo.dwPID;

	memcpy(m_struCurUsbLoginInfo.szSerialNumber, struUsbDeviceInfo.szSerialNumber, MAX_SERIAL_NUMBER_LEN);
	memcpy(m_struCurUsbLoginInfo.szUserName, szUserName, MAX_USERNAME_LEN);
	memcpy(m_struCurUsbLoginInfo.szPassword, szPassword, MAX_PASSWORD_LEN);

	struDeviceRegRes.dwSize = sizeof(struDeviceRegRes);


	m_lUserID = USB_Login(&m_struCurUsbLoginInfo, &struDeviceRegRes);
	printf("Login m_lUserID = [%d]\r\n", m_lUserID);
	if (USB_INVALID_USERID == m_lUserID)
	{
		DWORD dwError = USB_GetLastError();
		//dzlog_error("FAILED USB_Login() ErrorCode = [%d], ErrorMsg = [%s]\", dwError, USB_GetErrorMsg(dwError));
	}
	else
	{
		//dzlog_info("SUCCESS USB_Login() \r\nDevice Register Information:\r\n Deviec Name:%s\r\n Device Serial Number:%s", struDeviceRegRes.szDeviceName, struDeviceRegRes.szSerialNumber);

		dzlog_info("USB_Login success!"); //缺陷测试
		//dzlog_info("error code [%d]", USB_GetLastError()); //缺陷测试
	}


	hUsbCamera->m_struCurUsbLoginInfo = m_struCurUsbLoginInfo;
	hUsbCamera->m_lUserID             = m_lUserID;


	return ret;
}


/*
 *
 */
int UsbCameraStreamOn(UsbCameraHandle hUsbCamera, fnStreamCallBack   DeviceCallBack)
{
	int ret = 0;

	USB_CONFIG_INPUT_INFO struConfigInputInfo2 = { 0 };
	USB_CONFIG_OUTPUT_INFO struConfigOutputInfo2 = { 0 };
	USB_VIDEO_PARAM struVideoParam = { 0 };

	struVideoParam.dwWidth  = 256;   //热成像参数配置
	struVideoParam.dwHeight = 392;

	struVideoParam.dwFramerate = 25; //fps

	struVideoParam.dwVideoFormat = USB_STREAM_YUY2;

	memset(&struConfigInputInfo2, 0, sizeof(struConfigInputInfo2));
	memset(&struConfigOutputInfo2, 0, sizeof(struConfigOutputInfo2));
	struConfigInputInfo2.lpInBuffer = &struVideoParam;
	struConfigInputInfo2.dwInBufferSize = sizeof(struVideoParam);

	dzlog_info("StreamCallback m_lUserID [%d]", hUsbCamera->m_lUserID);
	if (USB_SetDeviceConfig(hUsbCamera->m_lUserID, USB_SET_VIDEO_PARAM, &struConfigInputInfo2, &struConfigOutputInfo2))
	{
		dzlog_info("SUCCESS USB_SetDeviceConfig()  USB_SET_VIDEO_PARAM");
	}
	else
	{
		dzlog_error("failed USB_SetDeviceConfig() USB_SET_VIDEO_PARAM err[%d]", USB_GetLastError());
		USB_Logout(hUsbCamera->m_lUserID);
		USB_Cleanup();
		sleep(1);
		return -1;
	}


	USB_STREAM_CALLBACK_PARAM struDecCbInfo = { 0 };
	struDecCbInfo.dwStreamType = USB_STREAM_YUY2;

	//struDecCbInfo.pUser = this;
	struDecCbInfo.pUser = NULL;
	struDecCbInfo.funcStreamCallBack = fnStreamCallBack(DeviceCallBack);
	struDecCbInfo.dwSize = sizeof(struDecCbInfo);
	hUsbCamera->m_iCallBackChannel = USB_StartStreamCallback(hUsbCamera->m_lUserID, &struDecCbInfo);
	if (hUsbCamera->m_iCallBackChannel < 0)
	{
		dzlog_error("Set Device Stream Callback Parameters Failed, errorcode [%d]", USB_GetLastError());
		return -1;
	}
	else
	{
		dzlog_info("USB_StartStreamCallback() ok");
	}


	return ret;
}


/*
 *
 */
int UsbCameraStreamOff(UsbCameraHandle hUsbCamera)
{
	int ret = 0;

	if (!USB_StopChannel(hUsbCamera->m_lUserID, hUsbCamera->m_iCallBackChannel))
	{
		dzlog_error("USB_StopChannel Failed, errorcode [%d]", USB_GetLastError());
	}
	else
	{
		dzlog_info("USB_StopChannel success");
	}


	return ret;
}














