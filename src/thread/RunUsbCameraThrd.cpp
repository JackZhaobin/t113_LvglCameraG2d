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
static MbxVideoHandle       ghMbxVideo = NULL;

static VideoSyncHandle      ghVideoSync_usb =NULL;

/*
 *
 */

 #if 0
void __stdcall DeviceCallBack(LONG handle, USB_FRAME_INFO *pFrameInfo, void* pUser)
{

	static int32_t   cnt = 0, flag = 0;
	uint32_t         num;
	int              ret;
	VideoFrameHandle hVideoFrame;

	struct timeval     tv;
	long long timestamp_now, timestamp_save;
	static int np = 0;


    gettimeofday(&tv, NULL);
    timestamp_now = secs_to_msecs(tv.tv_sec, tv.tv_usec);
	printf("RunUsbCameraThrdFxn DeviceCallBack: the interval of two frames is %lld ms, np = %d\n", timestamp_now - timestamp_save, np++);
	timestamp_save = timestamp_now;
	

	num = MBX_getActiveEntity(ghMbxVideo->mbx_dst2src);
	printf("valid mbx_dst2src num is %d\n", num);

	if(num > 0)
	{

		ret = MBX_pend(ghMbxVideo->mbx_dst2src, (void **)&hVideoFrame);
		if(ret == MBX_OK)
		{
			hVideoFrame->u32DataLen =  pFrameInfo->dwBufSize;
			memcpy(hVideoFrame->buf, pFrameInfo->pBuf, pFrameInfo->dwBufSize);
			hVideoFrame->capDataType = CAP_DATA_USB;

			ret = MBX_post(ghMbxVideo->mbx_mid, hVideoFrame, 0);
			if(ret != MBX_OK)
			{
				dzlog_warn("Has no valid mailbox to mbx_mid, Full");
			}

			printf("valid mbx_mid num is %d\n",  MBX_getActiveEntity(ghMbxVideo->mbx_mid));

/*
			ret = MBX_post(ghMbxVideo->mbx_src2dst, hVideoFrame, 0);
			if(ret != MBX_OK)
			{
				dzlog_warn("Has no valid mailbox to mbx_src2dst, Full");
			}

			printf("valid mbx_src2dst num is %d\n",  MBX_getActiveEntity(ghMbxVideo->mbx_src2dst));*/
		}
		else
		{
			printf("Has no valid mailbox from mbx_dst2src, Empty");
		}

	}
	else
	{
		printf("Has no valid num");
	}
}
#endif


void __stdcall DeviceCallBack(LONG handle, USB_FRAME_INFO *pFrameInfo, void* pUser)
{

	static int32_t   cnt = 0, flag = 0;
	uint32_t         num;
	int              ret;
	VideoFrameHandle hVideoFrame;

	struct timeval     tv;
	static long long timestamp_now, timestamp_save;
	static int np = 0;


    gettimeofday(&tv, NULL);
    timestamp_now = secs_to_msecs(tv.tv_sec, tv.tv_usec);
	printf("RunUsbCameraThrdFxn DeviceCallBack: dwWidth = %d, dwHeight = %d, dwBufSize = %d, dwStreamType = %d\n", 
		    pFrameInfo->dwWidth, pFrameInfo->dwHeight, pFrameInfo->dwBufSize, pFrameInfo->dwStreamType);
	
	printf("RunUsbCameraThrdFxn DeviceCallBack: the interval of two frames is %lld ms, np = %d\n", timestamp_now - timestamp_save, np++);
	timestamp_save = timestamp_now;


	//void VideoSyncWriteFrame(FrameBufferHandle buffer, unsigned char* data, uint32_t  dataLen, char type, pthread_cond_t *fusion_cond)
	
	if(ghVideoSync_usb != NULL)
	{
		printf("VideoSyncWriteFrame np = %d\n", np);
		VideoSyncWriteFrame(&ghVideoSync_usb->usb_camera_buffer, pFrameInfo->pBuf, pFrameInfo->dwBufSize, CAP_DATA_USB, &ghVideoSync_usb->fusion_cond, &ghVideoSync_usb->fusion_mutex);
	}

	
#if 0
	num = MBX_getActiveEntity(ghMbxVideo->mbx_dst2src);
	printf("valid mbx_dst2src num is %d\n", num);

	if(num > 0)
	{

		ret = MBX_pend(ghMbxVideo->mbx_dst2src, (void **)&hVideoFrame);
		if(ret == MBX_OK)
		{
			hVideoFrame->u32DataLen =  pFrameInfo->dwBufSize;
			memcpy(hVideoFrame->buf, pFrameInfo->pBuf, pFrameInfo->dwBufSize);
			hVideoFrame->capDataType = CAP_DATA_USB;

			ret = MBX_post(ghMbxVideo->mbx_mid, hVideoFrame, 0);
			if(ret != MBX_OK)
			{
				dzlog_warn("Has no valid mailbox to mbx_mid, Full");
			}

			printf("valid mbx_mid num is %d\n",  MBX_getActiveEntity(ghMbxVideo->mbx_mid));

/*
			ret = MBX_post(ghMbxVideo->mbx_src2dst, hVideoFrame, 0);
			if(ret != MBX_OK)
			{
				dzlog_warn("Has no valid mailbox to mbx_src2dst, Full");
			}

			printf("valid mbx_src2dst num is %d\n",  MBX_getActiveEntity(ghMbxVideo->mbx_src2dst));*/
		}
		else
		{
			printf("Has no valid mailbox from mbx_dst2src, Empty");
		}

	}
	else
	{
		printf("Has no valid num");
	}
#endif
}

/*
 *
 */
void *RunUsbCameraThrdFxn(void *arg)
{

	int ret = 0;
	SysRunParamHandle  hSysRunParam = (SysRunParamHandle)arg;
	UsbCameraHandle    hUsbCamera   = hSysRunParam->hUsbCamera;

	ghMbxVideo = hSysRunParam->hMbxVideo;

	ret = UsbCameraInit(hUsbCamera);
	if(ret < 0)
		goto EXIT;

	UsbCameraLogin(hUsbCamera);


	UsbCameraStreamOn(hUsbCamera, DeviceCallBack);

	system("rm -rf test.dat");


	if(hSysRunParam->hVideoSync != NULL)
	{
		ghVideoSync_usb = hSysRunParam->hVideoSync;
	}
	

	/*
	 *
	 */
	while(1)
	{



		sleep(1);

		/*test G2D and save file RGB -1024*600*/
	}


EXIT:
	 pthread_exit(NULL); // 线程退出
}
