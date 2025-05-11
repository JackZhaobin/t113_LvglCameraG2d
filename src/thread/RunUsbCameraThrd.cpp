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
/*
 *
 */
void __stdcall DeviceCallBack(LONG handle, USB_FRAME_INFO *pFrameInfo, void* pUser)
{

	static int32_t   cnt = 0, flag = 0;
	uint32_t         num;
	int              ret;
	VideoFrameHandle hVideoFrame;

	struct timeval     tv;
	long long timestamp_now, timestamp_save;
	static int np = 0;

/*
	if(cnt++ % 100 == 0)
	{
		// FrameLen[200704]
		printf("DeviceCallBackLocal:handle[%d], StreamType[%d], FrameLen[%d], RealFrameRate[%d] cnt = %d",
			  handle, pFrameInfo->dwStreamType, pFrameInfo->dwBufSize, pFrameInfo->dwFrameRate, cnt);

		//For test
		 time_t now = time(NULL);

		 // 将当前时间转换为 tm 结构
		 struct tm *tm_info = localtime(&now);
		 printf("currentData: %04d-%02d-%02d %02d:%02d:%02d\n",
					tm_info->tm_year + 1900, // 年份（从1900年开始计数）
					tm_info->tm_mon + 1,     // 月份（0-11，需要加1）
					tm_info->tm_mday,        // 日期
					tm_info->tm_hour,        // 小时
					tm_info->tm_min,         // 分钟
					tm_info->tm_sec);        // 秒钟

	}

	struct timespec    start;
	clock_gettime(CLOCK_MONOTONIC, &start);
	printf("current frame  DeviceCallBack Cnt = %d, time is  %lld secs, %lld ns", cnt, start.tv_sec, start.tv_nsec);

*/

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

			printf("valid mbx_midt num is %d\n",  MBX_getActiveEntity(ghMbxVideo->mbx_mid));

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




	/*For test*/
	/*
	if(cnt % 100 == 0)
	{
		writeFile("test.dat", pFrameInfo->pBuf, pFrameInfo->dwBufSize);
	}*/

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
