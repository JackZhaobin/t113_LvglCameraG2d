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

	G2dParamHandle     hG2dParam    = &hSysRunParam->mG2dParam;
	G2dCtrlHandle      hG2dCtrl   = hSysRunParam->hG2dCtrl;
	eCAP_DATA_TYPE     capDataType; 

	
	
	VideoSyncHandle 	   hVideoSync = hSysRunParam->hVideoSync;

	DvpCameraParamHandle hDvpCameraParam = NULL;

	long long timestamp_now, timestamp_save, timestamp_temp;
	int np = 0;


#if 0
	G2dCtrlInit(&hG2dCtrl->mG2dFeature[G2D_CTRL_USB_CAMERA], &hG2dParam->mG2dModeSetting[G2D_JSON_USB_CAMERA]);
	G2dCtrlInit(&hG2dCtrl->mG2dFeature[G2D_CTRL_DVP_CAMERA], &hG2dParam->mG2dModeSetting[G2D_JSON_DVP_CAMERA]);
	G2dBltInit(&hG2dCtrl->mG2dBld, &hG2dParam->mG2dBldSetting);
	G2dTconInit(&hG2dCtrl->mG2dTcon.mG2dFeature, &hG2dParam->mG2dTconSetting);

#endif

	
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
			continue;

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
		printf("RunDvpCameraThrdFxn: the interval of two frames is %lld ms, len = %d,  np = %d\n", timestamp_now - timestamp_save,  hDvpCameraParam->buffers[buf.index].length[0], np++);
		timestamp_save = timestamp_now;

		//writeFile("640_480_0831v01.yuv", hDvpCameraParam->buffers[buf.index].start[0], hDvpCameraParam->buffers[buf.index].length[0]);

		/*发送给融合线程*/
		 VideoSyncWriteFrame(&hVideoSync->dvp_camera_buffer, hDvpCameraParam->buffers[buf.index].start[0], hDvpCameraParam->buffers[buf.index].length[0], CAP_DATA_DVP, &hVideoSync->fusion_cond, &hVideoSync->fusion_mutex);

		
		/* qbuf */
		if (ioctl(hDvpCameraParam->videofd, VIDIOC_QBUF, &buf) == 0)
			printf("************QBUF[%d] FINISH**************\n", buf.index);
		else
			printf("*****QBUF FAIL*****\n");

	}

	while(1)
	{

		ret = MBX_pend(hMbxVideo->mbx_mid, (void **)&hVideoFrame);
		if(ret == MBX_OK)
		{

			tv.tv_sec = 2;
			tv.tv_usec = 0;

			
			gettimeofday(&tv, NULL);
			timestamp_save = secs_to_msecs(tv.tv_sec, tv.tv_usec);

			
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
			 printf("RunDvpCameraThrdFxn: the interval of select is %lld ms, np = %d\n", timestamp_now - timestamp_save, np++);

			 


		     gettimeofday(&tv, NULL);
			 timestamp_now = secs_to_msecs(tv.tv_sec, tv.tv_usec);
			 printf("RunDvpCameraThrdFxn: the interval of two frames is %lld ms, np = %d\n", timestamp_now - timestamp_save, np++);
			 timestamp_save = timestamp_now;


			 /*保存到文件*/
			 printf("index: %d, bytesused;%d\n", buf.index, hDvpCameraParam->buffers[buf.index].length[0]);

		





			/*usb camera yuv->argb*/
			capDataType = hVideoFrame->capDataType;
			printf("GET :capDataType = %d, hVideoFrame->buf = %p, hVideoFrame->u32DataLen = %d, cnt = %d\n", capDataType, hVideoFrame->buf, hVideoFrame->u32DataLen, cnt++);
			memcpy(hG2dCtrl->mG2dFeature[capDataType].src_ion.virt_addr, hVideoFrame->buf, hVideoFrame->u32DataLen);


			//pthread_mutex_lock(&hSysRunParam->lock_g2d);
			G2dCtrlBlt(hG2dCtrl, (eG2D_CTRL_CAMERA_TYPE)capDataType);
			//pthread_mutex_unlock(&hSysRunParam->lock_g2d);
			

			/*dvp camera yuv->argb*/
			capDataType = CAP_DATA_DVP;
			memcpy(hG2dCtrl->mG2dFeature[capDataType].src_ion.virt_addr, hDvpCameraParam->buffers[buf.index].start[0], hDvpCameraParam->buffers[buf.index].length[0]);

			//pthread_mutex_lock(&hSysRunParam->lock_g2d);
			G2dCtrlBlt(hG2dCtrl, (eG2D_CTRL_CAMERA_TYPE)capDataType);
			//pthread_mutex_unlock(&hSysRunParam->lock_g2d);


			/*argb + argb -->argb  使用生成的argb的结果作为源，直接赋值给fd 不需要重新申请物理内存！ */				
			hG2dCtrl->mG2dBld.info.src_image[0].fd = hG2dCtrl->mG2dFeature[CAP_DATA_USB].info.blt.dst_image_h.fd;
			hG2dCtrl->mG2dBld.info.src_image[1].fd = hG2dCtrl->mG2dFeature[CAP_DATA_DVP].info.blt.dst_image_h.fd;

			hG2dCtrl->mG2dBld.info.src_image[0].alpha = np %255;
			hG2dCtrl->mG2dBld.info.src_image[1].alpha = 255 - hG2dCtrl->mG2dBld.info.src_image[0].alpha;

			//pthread_mutex_lock(&hSysRunParam->lock_g2d);
			G2dCtrlBlt(hG2dCtrl, G2D_CTRL_G2D_BLT);
			//pthread_mutex_unlock(&hSysRunParam->lock_g2d);

		
			//hVideoFrame->u32DataLen =  hDvpCameraParam->buffers[buf.index].length[0];
			//memcpy(hVideoFrame->buf, hDvpCameraParam->buffers[buf.index].start[0], hDvpCameraParam->buffers[buf.index].length[0]);
			//hVideoFrame->capDataType = CAP_DATA_DVP;




			hVideoFrame->u32DataLen =  hG2dCtrl->mG2dBld.out_size;
			memcpy(hVideoFrame->buf, hG2dCtrl->mG2dBld.dst_ion.virt_addr, hVideoFrame->u32DataLen );
			
			//printf("POST capDataType = %d, hVideoFrame->buf = %p, hVideoFrame->u32DataLen = %d\n", hVideoFrame->capDataType, hVideoFrame->buf, hVideoFrame->u32DataLen);

			ret = MBX_post(hMbxVideo->mbx_src2dst, hVideoFrame, 0);
			if(ret != MBX_OK)
			{
				printf("Has no valid mailbox to mbx_src2dst, Full");
			}

			//printf("valid mbx_src2dst num is %d\n",  MBX_getActiveEntity(hMbxVideo->mbx_src2dst));


			 /*argb--> yuv*/
			//pthread_mutex_lock(&hSysRunParam->lock_tcon);
			G2dCtrlBlt(hG2dCtrl, G2D_CTRL_G2D_TCON);
			//pthread_mutex_unlock(&hSysRunParam->lock_tcon);
		
			gettimeofday(&tv, NULL);
			timestamp_now = secs_to_msecs(tv.tv_sec, tv.tv_usec);
			printf("RunDvpCameraThrdFxn: the interval of Blt is %lld ms, np = %d\n", timestamp_now - timestamp_save, np);
			timestamp_temp=timestamp_now;


			 
			//sem_post(&hSysRunParam->sem);
			writeFile("640_480_0525v02.yuv", hG2dCtrl->mG2dTcon.mG2dFeature.dst_ion.virt_addr, hG2dCtrl->mG2dTcon.mG2dFeature.out_size);

			gettimeofday(&tv, NULL);
			timestamp_now = secs_to_msecs(tv.tv_sec, tv.tv_usec);
			printf("RunDvpCameraThrdFxn: the interval of writeFile is %lld ms, np = %d\n", timestamp_now - timestamp_temp, np);
			


			/* qbuf */
			 if (ioctl(hDvpCameraParam->videofd, VIDIOC_QBUF, &buf) == 0)
				printf("************QBUF[%d] FINISH**************\n", buf.index);
			 else
				printf("*****QBUF FAIL*****\n");

			
		}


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
		num = MBX_getActiveEntity(hMbxVideo->mbx_mid);
		printf("valid mbx_mid num is %d\n", num);
		if(num > 0)
		{

			ret = MBX_pend(hMbxVideo->mbx_mid, (void **)&hVideoFrame);
			if(ret == MBX_OK)
			{

				/*usb camera yuv->argb*/
				capDataType = hVideoFrame->capDataType;
				printf("GET :capDataType = %d, hVideoFrame->buf = %p, hVideoFrame->u32DataLen = %d, cnt = %d\n", capDataType, hVideoFrame->buf, hVideoFrame->u32DataLen, cnt++);
				memcpy(hG2dCtrl->mG2dFeature[capDataType].src_ion.virt_addr, hVideoFrame->buf, hVideoFrame->u32DataLen);


				//pthread_mutex_lock(&hSysRunParam->lock_g2d);
				G2dCtrlBlt(hG2dCtrl, (eG2D_CTRL_CAMERA_TYPE)capDataType);
				//pthread_mutex_unlock(&hSysRunParam->lock_g2d);
				

				/*dvp camera yuv->argb*/
				capDataType = CAP_DATA_DVP;
				memcpy(hG2dCtrl->mG2dFeature[capDataType].src_ion.virt_addr, hDvpCameraParam->buffers[buf.index].start[0], hDvpCameraParam->buffers[buf.index].length[0]);

				//pthread_mutex_lock(&hSysRunParam->lock_g2d);
				G2dCtrlBlt(hG2dCtrl, (eG2D_CTRL_CAMERA_TYPE)capDataType);
				//pthread_mutex_unlock(&hSysRunParam->lock_g2d);


				/*argb + argb -->argb  使用生成的argb的结果作为源，直接赋值给fd 不需要重新申请物理内存！ */				
				hG2dCtrl->mG2dBld.info.src_image[0].fd = hG2dCtrl->mG2dFeature[CAP_DATA_USB].info.blt.dst_image_h.fd;
				hG2dCtrl->mG2dBld.info.src_image[1].fd = hG2dCtrl->mG2dFeature[CAP_DATA_DVP].info.blt.dst_image_h.fd;

				hG2dCtrl->mG2dBld.info.src_image[0].alpha = np %255;
				hG2dCtrl->mG2dBld.info.src_image[1].alpha = 255 - hG2dCtrl->mG2dBld.info.src_image[0].alpha;

				//pthread_mutex_lock(&hSysRunParam->lock_g2d);
				G2dCtrlBlt(hG2dCtrl, G2D_CTRL_G2D_BLT);
				//pthread_mutex_unlock(&hSysRunParam->lock_g2d);

			
				//hVideoFrame->u32DataLen =  hDvpCameraParam->buffers[buf.index].length[0];
				//memcpy(hVideoFrame->buf, hDvpCameraParam->buffers[buf.index].start[0], hDvpCameraParam->buffers[buf.index].length[0]);
				//hVideoFrame->capDataType = CAP_DATA_DVP;




	            hVideoFrame->u32DataLen =  hG2dCtrl->mG2dBld.out_size;
				memcpy(hVideoFrame->buf, hG2dCtrl->mG2dBld.dst_ion.virt_addr, hVideoFrame->u32DataLen );
				
				//printf("POST capDataType = %d, hVideoFrame->buf = %p, hVideoFrame->u32DataLen = %d\n", hVideoFrame->capDataType, hVideoFrame->buf, hVideoFrame->u32DataLen);

				ret = MBX_post(hMbxVideo->mbx_src2dst, hVideoFrame, 0);
				if(ret != MBX_OK)
				{
					printf("Has no valid mailbox to mbx_src2dst, Full");
				}

				//printf("valid mbx_src2dst num is %d\n",  MBX_getActiveEntity(hMbxVideo->mbx_src2dst));


				 /*argb--> yuv*/
	   			G2dCtrlBlt(hG2dCtrl, G2D_CTRL_G2D_TCON);
				//sem_post(&hSysRunParam->sem);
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
