/*
 * UsbCameraModule.h
 *
 *  Created on: 2024年12月27日
 *      Author: 86150
 */

#ifndef INCLUDE_MODULE_USBCAMERAMODULE_H_
#define INCLUDE_MODULE_USBCAMERAMODULE_H_


#include"HCUsbSDK.h"


typedef struct _tagUsbCameraParamObj{

#define MAX_USB_DEV_LEN 64

	USB_DEVICE_INFO     m_aDevInfo[MAX_USB_DEV_LEN];
	int                 m_iDevIndex = 0;
	USB_USER_LOGIN_INFO m_struCurUsbLoginInfo;
	int                 m_lUserID;
	int                 m_iDevNum = 0;
	int                 m_iCallBackChannel;//码流回传句柄

}UsbCameraParam, *UsbCameraHandle;


/*
 *
 */
UsbCameraHandle UsbCameraCreate();


/*
 *
 */
void UsbCameraDestroy(UsbCameraHandle hUsbCamera);

/*
 *
 */
int UsbCameraInit(UsbCameraHandle hUsbCamera);


/*
 *
 */
int UsbCameraLogin(UsbCameraHandle hUsbCamera);


/*
 *
 */
int UsbCameraStreamOn(UsbCameraHandle hUsbCamera, fnStreamCallBack   DeviceCallBack);


/*
 *
 */
int UsbCameraStreamOff(UsbCameraHandle hUsbCamera);

#endif /* INCLUDE_MODULE_USBCAMERAMODULE_H_ */
