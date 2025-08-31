/*
 * TconEncoderThrd.cpp
 *
 *  Created on: 2025年1月5日
 *      Author: 86150
 */
#include "Global.h"
#include "TconEncoderModule.h"
#include "TconEncoderThrd.h"
#include "App.h"
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <linux/fb.h>
#include <unistd.h>



static long long GetNowUs()
{
    struct timeval now;
    gettimeofday(&now, NULL);
    return now.tv_sec * 1000000 + now.tv_usec;
}




int DealEncoderEvent(SysRunParamHandle        hSysRunParam, char *buf, uint32_t *len)
{

	VencInputBuffer    inputBuffer;
	VencOutputBuffer   outputBuffer;
	long long		   time1 = 0;
	long long		   time2 = 0;
	long long		   time3 = 0;

	unsigned int	   sizeY;
	int 			   result = 0;
	int 			   testNumber = 0;
	FILE			   *out_file = NULL;


	G2dCtrlHandle      hG2dCtrl     = hSysRunParam->hG2dCtrl;
	EncoderTconHandle  hEncoderTcon = hSysRunParam->hEncoderTcon;


	GetOneAllocInputBuffer(hEncoderTcon->pVideoEnc, &inputBuffer);
	  
	if(hEncoderTcon->mEncodeParam.input_format == VENC_PIXEL_YUYV422 || hEncoderTcon->mEncodeParam.input_format == VENC_PIXEL_YVU422SP || hEncoderTcon->mEncodeParam.input_format == VENC_PIXEL_YUV422SP)
	{
		  unsigned int sizeY;

		  //sizeY = fread(inputBuffer.pAddrVirY, 1,
			//					baseConfig.nInputWidth*baseConfig.nInputHeight*2, in_file);
		  sizeY = hG2dCtrl->mG2dTcon.mG2dFeature.out_size;
		  memcpy(inputBuffer.pAddrVirY, hG2dCtrl->mG2dTcon.mG2dFeature.dst_ion.virt_addr, sizeY);
	}

	inputBuffer.bEnableCorp = 0;
	inputBuffer.sCropInfo.nLeft =  240;
	inputBuffer.sCropInfo.nTop =  240;
	inputBuffer.sCropInfo.nWidth =  240;
	inputBuffer.sCropInfo.nHeight =	240;

	FlushCacheAllocInputBuffer(hEncoderTcon->pVideoEnc, &inputBuffer);


	AddOneInputBuffer(hEncoderTcon->pVideoEnc, &inputBuffer);
	time1 = GetNowUs();
	VideoEncodeOneFrame(hEncoderTcon->pVideoEnc);
	time2 = GetNowUs();
	printf(" encode frame %u use time is %lldus...\n",testNumber,(time2-time1));
	time3 += time2-time1;

	/* return inputbuffer to encoder */
	AlreadyUsedInputBuffer(hEncoderTcon->pVideoEnc,&inputBuffer);
	ReturnOneAllocInputBuffer(hEncoderTcon->pVideoEnc, &inputBuffer);

	/* get encode data */
	result = GetOneBitstreamFrame(hEncoderTcon->pVideoEnc, &outputBuffer);
	if(result == -1)
	{
	   return -1;
	  
	}

	if(hEncoderTcon->mEncodeParam.encode_format == VENC_CODEC_JPEG)
	{
	   char jpeg_path[256];
	   sprintf(jpeg_path, "%u_%u_%u.jpeg",	hEncoderTcon->mEncodeParam.dst_width,
											 hEncoderTcon->mEncodeParam.dst_height, testNumber++);


	   out_file = fopen(jpeg_path, "wb");
	   if(out_file == NULL)
	   {
		   printf(" open %s fail\n", jpeg_path);
		   return -1;
	   }

	  /* write output data */
	  fwrite(outputBuffer.pData0, 1, outputBuffer.nSize0, out_file);
	  memcpy(buf, outputBuffer.pData0, outputBuffer.nSize0);
	  *len = outputBuffer.nSize0;

	  if(outputBuffer.nSize1)
	  {

	  	 fwrite(outputBuffer.pData1, 1, outputBuffer.nSize1, out_file);
		 memcpy(buf + *len, outputBuffer.pData1, outputBuffer.nSize1);
		 *len += outputBuffer.nSize1;

	  }
		  

	  fclose(out_file);
	  out_file = NULL;


	 

	}

	/* return outbuffer */
	FreeOneBitStreamFrame(hEncoderTcon->pVideoEnc, &outputBuffer);


	return 0;
}


void *TconEncoderThrdFxn(void *arg)
{

	SysRunParamHandle  hSysRunParam = (SysRunParamHandle)arg;
	G2dCtrlHandle      hG2dCtrl     = hSysRunParam->hG2dCtrl;
	G2dParamHandle     hG2dParam    = &hSysRunParam->mG2dParam;

	VideoFrameHandle   hVideoFrame;
	MbxEncoderHandle   hMbxEncoder = hSysRunParam->hMbxEncoder;
	

	int                ret = 0, num = 0, np = 0;


	struct timeval	   tv;
	long long          timestamp_now, timestamp_save;



    int fd;
    void *fb_map;
    struct fb_fix_screeninfo finfo;
    struct fb_var_screeninfo vinfo;
    
    // 打开帧缓冲设备
    fd = open("/dev/fb0", O_RDWR);
    if (fd < 0) {
        perror("无法打开帧缓冲设备");
        return 1;
    }
    
    // 获取固定屏幕信息
    if (ioctl(fd, FBIOGET_FSCREENINFO, &finfo) < 0) {
        perror("faile to get FBIOGET_FSCREENINFO");
        close(fd);
        return 1;
    }
    
    // 获取可变屏幕信息
    if (ioctl(fd, FBIOGET_VSCREENINFO, &vinfo) < 0) {
        perror("failed to get FBIOGET_VSCREENINFO");
        close(fd);
        return 1;
    }
    
    // 计算帧缓冲大小
    long screensize = vinfo.xres * vinfo.yres * vinfo.bits_per_pixel / 8;
    
    // 映射帧缓冲到虚拟内存
    fb_map = mmap(NULL, screensize, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (fb_map == MAP_FAILED) {
        perror("mmap failed");
        close(fd);
        return 1;
    }
    
    printf("fb phy addr: 0x%lx\n", (unsigned long)finfo.smem_start);
    printf("fb vir addr: %p\n", fb_map);
    printf("fb size: %ld bytes\n", screensize);


	
	hSysRunParam->hEncoderTcon = EncoderTconInit(&hG2dParam->mEncoderTconSetting);
	if(hSysRunParam->hEncoderTcon  == NULL)
	{
		dzlog_error("hSysRunParam->hEncoderTcon  == NULL, error!");
	}
	
	while(1)
	{
		sem_wait(&hSysRunParam->sem);

		
		gettimeofday(&tv, NULL);
		timestamp_now = secs_to_msecs(tv.tv_sec, tv.tv_usec);
		printf("TconEncoderThrdFxn: the interval of two frames is %lld ms, np = %d\n", timestamp_now - timestamp_save, np++);
		timestamp_save = timestamp_now;

		/*argb--> yuv*/
		pthread_mutex_lock(&hSysRunParam->lock_g2d);
		
			//pthread_mutex_lock(&hSysRunParam->lock_tcon);
		memcpy(hG2dCtrl->mG2dTcon.mG2dFeature.src_ion.virt_addr, fb_map, hG2dCtrl->mG2dTcon.mG2dFeature.in_size);
   		G2dCtrlBlt(hG2dCtrl, G2D_CTRL_G2D_TCON);
			//pthread_mutex_lock(&hSysRunParam->lock_tcon);
			
		pthread_mutex_unlock(&hSysRunParam->lock_g2d);

		//writeFile("640_480_0525v01.yuv", hG2dCtrl->mG2dTcon.mG2dFeature.dst_ion.virt_addr, hG2dCtrl->mG2dTcon.mG2dFeature.out_size);

#if 0
		num = MBX_getActiveEntity(hMbxEncoder->mbx_dst2src);
		if(num > 0)
		{
			ret = MBX_pend(hMbxEncoder->mbx_dst2src, (void **)&hVideoFrame);
			if(ret == MBX_OK)
			{
			    ret = DealEncoderEvent(hSysRunParam, hVideoFrame->buf, &hVideoFrame->u32DataLen);
				if(ret < 0)
				{
					goto OUT;
				}

				ret = MBX_post(hMbxEncoder->mbx_src2dst, hVideoFrame, 0);
				if(ret != MBX_OK)
				{
					dzlog_warn("Has no valid mailbox to mbx_src2dst, Full");
				}
			}
			else
			{
				dzlog_warn("Has no valid mailbox from mbx_dst2src, Empty");
			}
		}
		else
		{
			dzlog_warn("MBX_getActiveEntity hMbxEncoder->mbx_dst2src num = 0");
		}
#endif

		
	}

OUT:

	EncoderTconDeInit(hSysRunParam->hEncoderTcon);

}
