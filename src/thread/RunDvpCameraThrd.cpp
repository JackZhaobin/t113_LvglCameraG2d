/*
 * RunDvpCameraThrd.cpp
 *
 *  Created on: 2025年1月5日
 *      Author: 86150
 */
#include "Global.h"
#include "DvpCameraModule.h"
#include "App.h"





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

	
	while(1)
	{
		tv.tv_sec = 2;
		tv.tv_usec = 0;

		clock_gettime(CLOCK_MONOTONIC, &start);
		FD_ZERO(&fds);
		FD_SET(hDvpCameraParam->videofd, &fds);
		ret = select(hDvpCameraParam->videofd + 1, &fds, NULL, NULL, &tv);
		if (ret == -1)
		{
			dzlog_error(" select error\n");
			continue;
		}
		else if (ret == 0)
		{
			dzlog_error(" camera%d select timeout,end capture thread!\n", hDvpCameraParam->camera_index);
			ret = -1;
			//continue;
			break;
		}

		clock_gettime(CLOCK_MONOTONIC, &end);
		elapsed_time = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
		dzlog_info("Dvp stream on, one pic take times: %.9fs, cnt = %d", elapsed_time, cnt++);

		/* dqbuf */
		ret = ioctl(hDvpCameraParam->videofd, VIDIOC_DQBUF, &buf);
		 if (ret == 0)
			dzlog_info("*****DQBUF[%d] FINISH*****\n", buf.index);
		else
			dzlog_error("****DQBUF FAIL*****\n");



		/*保存到文件*/
		dzlog_info("index: %d, bytesused;%d", buf.index, hDvpCameraParam->buffers[buf.index].length[0]);
		//writeFile(SAVE_VIDEO_FILE_NAME, hCameraParam->buffers[buf.index].start[0],  buf.bytesused);


		//writeFile(SAVE_VIDEO_FILE_NAME, hCameraParam->buffers[buf.index].start[0],  hCameraParam->buffers[buf.index].length[0]);
		num = MBX_getActiveEntity(hMbxVideo->mbx_dst2src);
		dzlog_info("valid mbx_dst2src num is %d", num);

		if(num > 0)
		{

			ret = MBX_pend(hMbxVideo->mbx_dst2src, (void **)&hVideoFrame);
			if(ret == MBX_OK)
			{
				hVideoFrame->u32DataLen =  hDvpCameraParam->buffers[buf.index].length[0];
				
				memcpy(hVideoFrame->buf, hDvpCameraParam->buffers[buf.index].start[0], hDvpCameraParam->buffers[buf.index].length[0]);
				hVideoFrame->capDataType = CAP_DATA_DVP;

				dzlog_info("POST capDataType = %d, hVideoFrame->buf = %p, hVideoFrame->u32DataLen = %d", hVideoFrame->capDataType, hVideoFrame->buf, hVideoFrame->u32DataLen);

				ret = MBX_post(hMbxVideo->mbx_src2dst, hVideoFrame, 0);
				if(ret != MBX_OK)
				{
					dzlog_warn("Has no valid mailbox to mbx_src2dst, Full");
				}

				dzlog_info("valid mbx_src2dst num is %d",  MBX_getActiveEntity(hMbxVideo->mbx_src2dst));
			}
			else
			{
				dzlog_warn("Has no valid mailbox from mbx_dst2src, Empty");
			}

		}
		else
		{
			dzlog_info("Has no valid num");
		}

		/* qbuf */
		 if (ioctl(hDvpCameraParam->videofd, VIDIOC_QBUF, &buf) == 0)
		 	dzlog_info("************QBUF[%d] FINISH**************\n", buf.index);
		 else
			dzlog_error("*****QBUF FAIL*****\n");

	}
}
