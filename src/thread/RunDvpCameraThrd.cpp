/*
 * RunDvpCameraThrd.cpp
 *
 *  Created on: 2025年1月5日
 *      Author: 86150
 */
#include "Global.h"
#include "DvpCameraModule.h"
#include "App.h"



/*
 *
 */
void *RunDvpCameraThrdFxn(void *arg)
{

	int        ret;
	uint32_t   num, cnt = 0;
	fd_set     fds;

	struct v4l2_buffer buf;
	struct timeval     tv;
	struct timespec    start, end; // 定义起始和结束时间
	double             elapsed_time;

	SysRunParamHandle  hSysRunParam = (SysRunParamHandle)arg;
	VideoFrameHandle   hVideoFrame;
	MbxVideoHandle     hMbxVideo    = hSysRunParam->hMbxVideo;

	DvpCameraParamHandle hDvpCameraParam = NULL;

	long long timestamp_now, timestamp_save;
	int np = 0;
	
	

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

	//capture_photo(hDvpCameraParam);
	//return NULL;


	DvpCameraStreamOn(hDvpCameraParam);

	memset(&buf, 0, sizeof(struct v4l2_buffer));
	if (hDvpCameraParam->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
		buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	else
		buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

	buf.memory = V4L2_MEMORY_MMAP;
	if (hDvpCameraParam->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE) {
		buf.length = hDvpCameraParam->nplanes;
		buf.m.planes = (struct v4l2_plane *)calloc(hDvpCameraParam->nplanes, sizeof(struct v4l2_plane));
	}

	
	//while(np <= hDvpCameraParam->photo_num)
	while(1)
	{
		tv.tv_sec = 2;
		tv.tv_usec = 0;

		
		FD_ZERO(&fds);
		FD_SET(hDvpCameraParam->videofd, &fds);
		ret = select(hDvpCameraParam->videofd + 1, &fds, NULL, NULL, &tv);
		if (ret == -1)
		{
			printf(" select error\n");
			continue;
		}
		else if (ret == 0)
		{
			printf(" camera%d select timeout,end capture thread!\n", hDvpCameraParam->camera_index);
			ret = -1;
			break;
		}

		/* dqbuf */
		ret = ioctl(hDvpCameraParam->videofd, VIDIOC_DQBUF, &buf);
		 if (ret == 0)
			printf("*****DQBUF[%d] FINISH*****\n", buf.index);
		else
			printf("****DQBUF FAIL*****\n");


	     gettimeofday(&tv, NULL);
		 timestamp_now = secs_to_msecs(tv.tv_sec, tv.tv_usec);
		 printf("RunDvpCameraThrdFxn: the interval of two frames is %lld ms, np = %d\n", timestamp_now - timestamp_save, np++);
		 timestamp_save = timestamp_now;


		 /*保存到文件*/
		 printf("index: %d, bytesused;%d\n", buf.index, hDvpCameraParam->buffers[buf.index].length[0]);

		
		//writeFile(SAVE_VIDEO_FILE_NAME, hCameraParam->buffers[buf.index].start[0],  buf.bytesused);
		//writeFile(SAVE_VIDEO_FILE_NAME, hCameraParam->buffers[buf.index].start[0],  hCameraParam->buffers[buf.index].length[0]);
	#if 1
		num = MBX_getActiveEntity(hMbxVideo->mbx_dst2src);
		printf("valid mbx_dst2src num is %d\n", num);
		if(num > 0)
		{

			ret = MBX_pend(hMbxVideo->mbx_dst2src, (void **)&hVideoFrame);
			if(ret == MBX_OK)
			{
				hVideoFrame->u32DataLen =  hDvpCameraParam->buffers[buf.index].length[0];
				
				memcpy(hVideoFrame->buf, hDvpCameraParam->buffers[buf.index].start[0], hDvpCameraParam->buffers[buf.index].length[0]);
				hVideoFrame->capDataType = CAP_DATA_DVP;

	
				//printf("POST capDataType = %d, hVideoFrame->buf = %p, hVideoFrame->u32DataLen = %d\n", hVideoFrame->capDataType, hVideoFrame->buf, hVideoFrame->u32DataLen);

				ret = MBX_post(hMbxVideo->mbx_src2dst, hVideoFrame, 0);
				if(ret != MBX_OK)
				{
					printf("Has no valid mailbox to mbx_src2dst, Full");
				}

				//printf("valid mbx_src2dst num is %d\n",  MBX_getActiveEntity(hMbxVideo->mbx_src2dst));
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

		/* qbuf */
		 if (ioctl(hDvpCameraParam->videofd, VIDIOC_QBUF, &buf) == 0)
		 	printf("************QBUF[%d] FINISH**************\n", buf.index);
		 else
			printf("*****QBUF FAIL*****\n");

		

	}
	DvpCameraDeInit(hDvpCameraParam);
}
