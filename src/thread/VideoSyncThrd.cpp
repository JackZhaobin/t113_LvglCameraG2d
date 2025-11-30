//EncoderNetThrd.cpp
#include "Global.h"
#include "VideoSyncThrd.h"
#include "App.h"


void ProcessFusion_OnlyOne(SysRunParamHandle hSysRunParam , FrameData* frame_usb, int mode )
{

	static  unsigned int  np          = 0;

	G2dCtrlHandle	      hG2dCtrl    = hSysRunParam->hG2dCtrl;
	eCAP_DATA_TYPE	      capDataType; 

	
	MbxVideoHandle        hMbxVideo    = hSysRunParam->hMbxVideo;
	VideoFrameHandle      hVideoFrame;
	int                   num = 0;
	int                   ret = 0;

	/*usb camera yuv->argb*/
	//capDataType = CAP_DATA_USB;

	struct timeval     tv;
	static long long timestamp_before, timestamp_after;


    gettimeofday(&tv, NULL);
    timestamp_before = secs_to_msecs(tv.tv_sec, tv.tv_usec);

	capDataType= mode;
	memcpy(hG2dCtrl->mG2dFeature[capDataType].src_ion.virt_addr, frame_usb->buf, frame_usb->len);
	G2dCtrlBlt(hG2dCtrl, (eG2D_CTRL_CAMERA_TYPE)capDataType);

	gettimeofday(&tv, NULL);
    timestamp_after = secs_to_msecs(tv.tv_sec, tv.tv_usec);

	/*USB 大约1ms*/
	printf("Mode: %d  before= %lld ms, after = %lld ms, eclaps time = %d ms\n", mode, timestamp_before,  timestamp_after, timestamp_after - timestamp_before );


	num = MBX_getActiveEntity(hMbxVideo->mbx_dst2src);
	printf("valid mbx_dst2src num is %d\n", num);
	if(num > 0)
	{

		ret = MBX_pend(hMbxVideo->mbx_dst2src, (void **)&hVideoFrame);
		if(ret == MBX_OK)
		{
			hVideoFrame->u32DataLen =  hG2dCtrl->mG2dFeature[capDataType].out_size;
			memcpy(hVideoFrame->buf, hG2dCtrl->mG2dFeature[capDataType].dst_ion.virt_addr, hVideoFrame->u32DataLen );


			ret = MBX_post(hMbxVideo->mbx_src2dst, hVideoFrame, 0);
			if(ret != MBX_OK)
			{
				printf("Has no valid mailbox to mbx_src2dst, Full");
			}
			printf("valid mbx_src2dst num is %d\n",  MBX_getActiveEntity(hMbxVideo->mbx_src2dst));
			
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


/* */
void ProcessFusion(SysRunParamHandle hSysRunParam , FrameData* frame_usb, FrameData* frame_dvp)
{
	static  unsigned int  np          = 0;

	G2dCtrlHandle	      hG2dCtrl    = hSysRunParam->hG2dCtrl;
	eCAP_DATA_TYPE	      capDataType; 

	
	MbxVideoHandle        hMbxVideo    = hSysRunParam->hMbxVideo;
	VideoFrameHandle      hVideoFrame;
	int                   num = 0;
	int                   ret = 0;


	MbxEncoderHandle   hMbxEncoder = hSysRunParam->hMbxEncoder;
	VideoFrameHandle   hVideoFrameEncoder;

	struct timeval     tv;
	static long long timestamp_before, timestamp_after;
	long long timestamp_encoder_before, timestamp_encoder_after;


    gettimeofday(&tv, NULL);
    timestamp_before = secs_to_msecs(tv.tv_sec, tv.tv_usec);


	
	/*usb camera yuv->argb*/
	capDataType = CAP_DATA_USB;
	
	/* 测试memcpy耗时 */
	long long memcpy_start, memcpy_end, g2d_start, g2d_end;
	gettimeofday(&tv, NULL);
	memcpy_start = secs_to_msecs(tv.tv_sec, tv.tv_usec);
	memcpy(hG2dCtrl->mG2dFeature[capDataType].src_ion.virt_addr, frame_usb->buf, frame_usb->len);
	gettimeofday(&tv, NULL);
	memcpy_end = secs_to_msecs(tv.tv_sec, tv.tv_usec);
	printf("[USB Camera] memcpy: len=%d, elapsed=%lld ms (%.3f ms)\n", 
	       frame_usb->len, memcpy_end - memcpy_start, 
	       (memcpy_end - memcpy_start) / 1000.0);
	
	/* 测试G2dCtrlBlt耗时 */
	gettimeofday(&tv, NULL);
	g2d_start = secs_to_msecs(tv.tv_sec, tv.tv_usec);
	G2dCtrlBlt(hG2dCtrl, (eG2D_CTRL_CAMERA_TYPE)capDataType);
	gettimeofday(&tv, NULL);
	g2d_end = secs_to_msecs(tv.tv_sec, tv.tv_usec);
	printf("[USB Camera] G2dCtrlBlt: elapsed=%lld ms (%.3f ms)\n", 
	       g2d_end - g2d_start, 
	       (g2d_end - g2d_start) / 1000.0);
	
	/* 总耗时 */
	printf("[USB Camera] Total (memcpy+G2dCtrlBlt): elapsed=%lld ms (%.3f ms)\n\n", 
	       g2d_end - memcpy_start, 
	       (g2d_end - memcpy_start) / 1000.0);

	/*dvp camera yuv->argb*/
	capDataType = CAP_DATA_DVP;
	
	/* 测试memcpy耗时 */
	long long dvp_memcpy_start, dvp_memcpy_end, dvp_g2d_start, dvp_g2d_end;
	gettimeofday(&tv, NULL);
	dvp_memcpy_start = secs_to_msecs(tv.tv_sec, tv.tv_usec);
	memcpy(hG2dCtrl->mG2dFeature[capDataType].src_ion.virt_addr, frame_dvp->buf, frame_dvp->len);
	gettimeofday(&tv, NULL);
	dvp_memcpy_end = secs_to_msecs(tv.tv_sec, tv.tv_usec);
	printf("[DVP Camera] memcpy: len=%d, elapsed=%lld ms (%.3f ms)\n", 
	       frame_dvp->len, dvp_memcpy_end - dvp_memcpy_start, 
	       (dvp_memcpy_end - dvp_memcpy_start) / 1000.0);
	
	/* 测试G2dCtrlBlt耗时 */
	gettimeofday(&tv, NULL);
	dvp_g2d_start = secs_to_msecs(tv.tv_sec, tv.tv_usec);
	G2dCtrlBlt(hG2dCtrl, (eG2D_CTRL_CAMERA_TYPE)capDataType);
	gettimeofday(&tv, NULL);
	dvp_g2d_end = secs_to_msecs(tv.tv_sec, tv.tv_usec);
	printf("[DVP Camera] G2dCtrlBlt: elapsed=%lld ms (%.3f ms)\n", 
	       dvp_g2d_end - dvp_g2d_start, 
	       (dvp_g2d_end - dvp_g2d_start) / 1000.0);
	
	/* 总耗时 */
	printf("[DVP Camera] Total (memcpy+G2dCtrlBlt): elapsed=%lld ms (%.3f ms)\n\n", 
	       dvp_g2d_end - dvp_memcpy_start, 
	       (dvp_g2d_end - dvp_memcpy_start) / 1000.0);


	/*argb + argb -->argb  使用生成的argb的结果作为源 */				
	hG2dCtrl->mG2dBld.info.src_image[0].fd = hG2dCtrl->mG2dFeature[CAP_DATA_USB].info.blt.dst_image_h.fd;
	hG2dCtrl->mG2dBld.info.src_image[1].fd = hG2dCtrl->mG2dFeature[CAP_DATA_DVP].info.blt.dst_image_h.fd;

	hG2dCtrl->mG2dBld.info.src_image[0].alpha = np++ %255;
	hG2dCtrl->mG2dBld.info.src_image[1].alpha = 255 - hG2dCtrl->mG2dBld.info.src_image[0].alpha;
	
	/* 测试G2D_BLT (ARGB混合)耗时 */
	long long blt_start, blt_end;
	gettimeofday(&tv, NULL);
	blt_start = secs_to_msecs(tv.tv_sec, tv.tv_usec);
	G2dCtrlBlt(hG2dCtrl, G2D_CTRL_G2D_BLT);
	gettimeofday(&tv, NULL);
	blt_end = secs_to_msecs(tv.tv_sec, tv.tv_usec);
	printf("[G2D BLT] ARGB blend (USB+DVP): elapsed=%lld ms (%.3f ms)\n", 
	       blt_end - blt_start, 
	       (blt_end - blt_start) / 1000.0);

	/*argb-->yuv420*/


	gettimeofday(&tv, NULL);
    timestamp_after = secs_to_msecs(tv.tv_sec, tv.tv_usec);

	/*USB 大约1ms*/
	printf("ProcessFusion:  before= %lld ms, after = %lld ms, eclaps time = %d ms\n", timestamp_before,  timestamp_after, timestamp_after - timestamp_before );



	num = MBX_getActiveEntity(hMbxVideo->mbx_dst2src);
	printf("valid mbx_dst2src num is %d\n", num);
	if(num > 0)
	{

		ret = MBX_pend(hMbxVideo->mbx_dst2src, (void **)&hVideoFrame);
		if(ret == MBX_OK)
		{
			hVideoFrame->u32DataLen =  hG2dCtrl->mG2dBld.out_size;
			memcpy(hVideoFrame->buf, hG2dCtrl->mG2dBld.dst_ion.virt_addr, hVideoFrame->u32DataLen );


			ret = MBX_post(hMbxVideo->mbx_src2dst, hVideoFrame, 0);
			if(ret != MBX_OK)
			{
				printf("Has no valid mailbox to mbx_src2dst, Full");
			}
			printf("valid mbx_src2dst num is %d\n",  MBX_getActiveEntity(hMbxVideo->mbx_src2dst));
			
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

	num = MBX_getActiveEntity(hMbxEncoder->mbx_dst2src);
	printf("valid mbx_encoder_dst2src num is %d\n", num);
	if(num > 0)
	{
		ret = MBX_pend(hMbxEncoder->mbx_dst2src, (void **)&hVideoFrameEncoder);
		if(ret == MBX_OK)
		{
			/*ARGB->yuv420*/
			gettimeofday(&tv, NULL);
			timestamp_encoder_before = secs_to_msecs(tv.tv_sec, tv.tv_usec);
			G2dCtrlBlt(hG2dCtrl, G2D_CTRL_G2D_TCON);
			gettimeofday(&tv, NULL);
			timestamp_encoder_after = secs_to_msecs(tv.tv_sec, tv.tv_usec);

			printf("G2D_CTRL_G2D_TCON  G2dCtrlBlt:  before= %lld ms, after = %lld ms, eclaps time = %d ms\n", timestamp_encoder_before,  timestamp_encoder_after, timestamp_encoder_after - timestamp_encoder_before );

			hVideoFrameEncoder->u32DataLen =  hG2dCtrl->mG2dTcon.mG2dFeature.out_size;
			memcpy(hVideoFrameEncoder->buf, hG2dCtrl->mG2dTcon.mG2dFeature.dst_ion.virt_addr, hVideoFrameEncoder->u32DataLen );

			ret = MBX_post(hMbxEncoder->mbx_src2dst, hVideoFrameEncoder, 0);
			if(ret != MBX_OK)
			{
				printf("Has no valid mailbox to mbx_src2dst, Full");
			}
		}
		else
		{
			dzlog_warn("MBX_getActiveEntity hMbxEncoder->mbx_dst2src num = 0");
		}
	}
	else
	{
		printf("Has no valid num");
	}
#if 0
	if(np %25 == 0)
	{
		/*ARGB->yuv420*/
		gettimeofday(&tv, NULL);
    	timestamp_before = secs_to_msecs(tv.tv_sec, tv.tv_usec);


		G2dCtrlBlt(hG2dCtrl, G2D_CTRL_G2D_TCON);

		gettimeofday(&tv, NULL);
   		timestamp_after = secs_to_msecs(tv.tv_sec, tv.tv_usec);

		/*USB 大约1ms*/
		printf("G2D_CTRL_G2D_TCON  G2dCtrlBlt:  before= %lld ms, after = %lld ms, eclaps time = %d ms\n", timestamp_before,  timestamp_after, timestamp_after - timestamp_before );


		writeFile("320_240_1130v01.yuv", hG2dCtrl->mG2dTcon.mG2dFeature.dst_ion.virt_addr, hG2dCtrl->mG2dTcon.mG2dFeature.out_size);

		gettimeofday(&tv, NULL);
    	timestamp_before = secs_to_msecs(tv.tv_sec, tv.tv_usec);

		printf("G2D_CTRL_G2D_TCON  writeFile:  before= %lld ms, after = %lld ms, eclaps time = %d ms\n",  timestamp_after, timestamp_before, timestamp_before - timestamp_after  );


	}
#endif
	
}




void *VideoSyncThrdFxn(void *arg)
{

    int  ret     = 0;
	int  loopNum = 0;
	long long current_time ,temp_time ;


	int flag = 0;


	struct timeval     tv;
	static long long timestamp_now, timestamp_save;
	
	SysRunParamHandle hSysRunParam = (SysRunParamHandle)arg;
	G2dParamHandle     hG2dParam    = &hSysRunParam->mG2dParam;
	G2dCtrlHandle      hG2dCtrl     = hSysRunParam->hG2dCtrl;
	eCAP_DATA_TYPE     capDataType; 

    VideoSyncHandle   hVideoSync = hSysRunParam->hVideoSync;
	ret = VideoSyncInit(hVideoSync);
	if(ret < 0)
	{
		dzlog_error("Failed to VideoSyncInit!");
		return NULL;
	}

	/*初始化转码*/
	G2dCtrlInit(&hG2dCtrl->mG2dFeature[G2D_CTRL_USB_CAMERA], &hG2dParam->mG2dModeSetting[G2D_JSON_USB_CAMERA]);
	G2dCtrlInit(&hG2dCtrl->mG2dFeature[G2D_CTRL_DVP_CAMERA], &hG2dParam->mG2dModeSetting[G2D_JSON_DVP_CAMERA]);
	G2dBltInit(&hG2dCtrl->mG2dBld, &hG2dParam->mG2dBldSetting);

	/**/
	G2dTconInit(&hG2dCtrl->mG2dTcon.mG2dFeature, &hG2dParam->mG2dTconSetting);


    while(1)
    {

        pthread_mutex_lock(&hVideoSync->fusion_mutex);
		//printf("fusion_thread  before: current_time = %ld, temp_time = %ld ms \n", current_time, temp_time);
        
        // 等待新数据到达
        pthread_cond_wait(&hVideoSync->fusion_cond, &hVideoSync->fusion_mutex);

		//current_time = get_timestamp_ms();
		gettimeofday(&tv, NULL);
        timestamp_now = secs_to_msecs(tv.tv_sec, tv.tv_usec);

		printf("fusion_thread loopNum = %d, current_time = %lld ms, temp_time = %lld ms, eclapse time = %ld ms\n", loopNum++, timestamp_now, timestamp_save, timestamp_now-timestamp_save);

       // printf("fusion_thread loopNum = %d, current_time = %ld ms, temp_time = %ld ms, eclapse time = %ld ms\n",loopNum++, current_time, temp_time, current_time-temp_time);
		//temp_time = current_time;

		timestamp_save = timestamp_now;

		//printf("fusion_thread  after: current_time = %ld, temp_time = %ld ms \n", current_time, temp_time);
        
        // 方案选择：
        // 1. 使用最新帧融合（推荐）：简单高效，低延迟
        // 2. 使用时间同步融合：更精确，但可能延迟稍高
        // 当前使用最新帧方案：每个相机直接获取最新的一帧
        FrameData* frame_usb = find_and_consume_latest_frame(&hVideoSync->usb_camera_buffer);
        FrameData* frame_dvp = find_and_consume_latest_frame(&hVideoSync->dvp_camera_buffer);
        
        // 如果需要时间同步，可以改用以下方式：
        // FrameData* frame_usb = find_and_consume_closest_frame(&hVideoSync->usb_camera_buffer, timestamp_now);
        // FrameData* frame_dvp = find_and_consume_closest_frame(&hVideoSync->dvp_camera_buffer, timestamp_now);

        pthread_mutex_unlock(&hVideoSync->fusion_mutex);


		if (frame_usb || frame_dvp) 
		{
			/**/
			if(frame_usb && frame_dvp) 
			{
				flag = 1;
				// 记录时间戳差异（用于监控同步质量）
				long long time_diff = abs(frame_usb->timestamp_ms - frame_dvp->timestamp_ms);
				printf("frame_usb && frame_dvp: USB_ts=%lld ms, DVP_ts=%lld ms, time_diff=%lld ms\n", 
				       frame_usb->timestamp_ms, frame_dvp->timestamp_ms, time_diff);
				
				// 如果时间差过大，给出警告（可选）
				if(time_diff > 40) {
					printf("Warning: Large time difference between frames: %lld ms\n", time_diff);
				}
				
				ProcessFusion(hSysRunParam, frame_usb, frame_dvp);
				 /* 清理过旧的帧
				  * 使用最新帧融合时，只需要保留很短的时间窗口（50ms）
				  * 因为每次都是获取最新帧，不需要保留太多历史帧
				  * 50ms足够（25fps≈40ms/帧，30fps≈33ms/帧，保留1-2帧即可）
				  * 同时确保 read_idx 能向前移动，释放已消费的帧占用的空间
				  */
				cleanup_old_frames(&hVideoSync->usb_camera_buffer, timestamp_now, 50);
				cleanup_old_frames(&hVideoSync->dvp_camera_buffer, timestamp_now, 50);
			}
			else if((frame_dvp) && (flag == 0))
			{
				printf("frame_dvp only\n");
				ProcessFusion_OnlyOne(hSysRunParam, frame_dvp, CAP_DATA_DVP );
				cleanup_old_frames(&hVideoSync->dvp_camera_buffer, timestamp_now, 50);
			}
			else if((frame_usb)&&(flag == 0))
			{
				printf("frame_usb only\n");
				ProcessFusion_OnlyOne(hSysRunParam, frame_usb, CAP_DATA_USB );
				cleanup_old_frames(&hVideoSync->usb_camera_buffer, timestamp_now, 50);

			}
			else
			{
				printf("has no frame_usb and frame_dvp\n");
			}
		}

#if 0
		if(frame_dvp)
		{
			//ProcessFusion_OnlyOne(hSysRunParam, frame_usb, CAP_DATA_USB );
			//cleanup_old_frames(&hVideoSync->usb_camera_buffer, timestamp_now, 0);

			ProcessFusion_OnlyOne(hSysRunParam, frame_dvp, CAP_DATA_DVP );
			cleanup_old_frames(&hVideoSync->dvp_camera_buffer, timestamp_now, 0);
		}
#endif     
		
		/* 执行数据融合 */
#if 0
		if (frame_usb && frame_dvp) 
		{
			/**/
			ProcessFusion(hSysRunParam, frame_usb, frame_dvp);

			 /* 清理过旧的帧 */
			cleanup_old_frames(&hVideoSync->usb_camera_buffer, current_time, 0);
			cleanup_old_frames(&hVideoSync->dvp_camera_buffer, current_time, 0);
		}
#endif

    }
}
