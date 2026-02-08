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
	static int 			   testNumber = 0;
	FILE			   *out_file = NULL;


	G2dCtrlHandle      hG2dCtrl     = hSysRunParam->hG2dCtrl;
	EncoderTconHandle  hEncoderTcon = hSysRunParam->hEncoderTcon;
	VencBaseConfig *hBaseConfig  = &hEncoderTcon->baseConfig;

	GetOneAllocInputBuffer(hEncoderTcon->pVideoEnc, &inputBuffer);
	  
	if(hEncoderTcon->mEncodeParam.input_format == VENC_PIXEL_YUYV422 || hEncoderTcon->mEncodeParam.input_format == VENC_PIXEL_YVU422SP || hEncoderTcon->mEncodeParam.input_format == VENC_PIXEL_YUV422SP)
	{
		  unsigned int sizeY;

		  //sizeY = fread(inputBuffer.pAddrVirY, 1,
			//					baseConfig.nInputWidth*baseConfig.nInputHeight*2, in_file);
		  //sizeY = hG2dCtrl->mG2dTcon.mG2dFeature.out_size;
		  //memcpy(inputBuffer.pAddrVirY, hG2dCtrl->mG2dTcon.mG2dFeature.dst_ion.virt_addr, sizeY);
		  sizeY = hBaseConfig->nInputWidth*hBaseConfig->nInputHeight*2;
		  memcpy(inputBuffer.pAddrVirY, buf, *len);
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

	   printf("TconEncoderThrdFxn: writeFile %s\n", jpeg_path);
	   out_file = fopen(jpeg_path, "wb");
	   if(out_file == NULL)
	   {
		   printf(" open %s fail\n", jpeg_path);
		   return -1;
	   }

	  /* write output data */
	  fwrite(outputBuffer.pData0, 1, outputBuffer.nSize0, out_file);
	 // memcpy(buf, outputBuffer.pData0, outputBuffer.nSize0);
	  //*len = outputBuffer.nSize0;

	  if(outputBuffer.nSize1)
	  {

	  	 fwrite(outputBuffer.pData1, 1, outputBuffer.nSize1, out_file);
//		 memcpy(buf + *len, outputBuffer.pData1, outputBuffer.nSize1);
//		 *len += outputBuffer.nSize1;

	  }
	 // FreeOneBitStreamFrame(hEncoderTcon->pVideoEnc, &outputBuffer); 

	  fclose(out_file);
	  out_file = NULL;


	 

	}

	/* return outbuffer */
	FreeOneBitStreamFrame(hEncoderTcon->pVideoEnc, &outputBuffer);


	return 0;
}


int yuv422p_to_yuyv_buf(const unsigned char* nbuf, unsigned char* buf, 
	int width, int height)
{
if (!nbuf || !buf) {
return -1;
}

if (width <= 0 || height <= 0) {
return -1;
}

int y_size = width * height;
int uv_size = width * height / 2;

// YUV422P格式数据排列: Y平面 + U平面 + V平面
const unsigned char* y_plane = nbuf;
const unsigned char* u_plane = nbuf + y_size;
const unsigned char* v_plane = nbuf + y_size + uv_size;

int uv_width = width / 2;  // U/V平面宽度（水平下采样）

// YUYV格式：每两个像素占用4字节 [Y0, U, Y1, V]
// YUV422P已经是水平下采样，所以每2列共享一个U/V值，正好匹配YUYV
for (int y = 0; y < height; y++) {
for (int x = 0; x < width; x += 2) {
int y_idx = y * width + x;
int uv_x = x / 2;  // U/V平面的列索引（水平下采样）
int uv_y = y;      // U/V平面的行索引
int uv_idx = uv_y * uv_width + uv_x;

int yuyv_idx = y_idx * 2;

// 第一个像素 [Y0, U]
buf[yuyv_idx] = y_plane[y_idx];         // Y0
buf[yuyv_idx + 1] = u_plane[uv_idx];    // U

// 第二个像素 [Y1, V]
if (x + 1 < width) {
buf[yuyv_idx + 2] = y_plane[y_idx + 1]; // Y1
buf[yuyv_idx + 3] = v_plane[uv_idx];    // V
}
}
}

return 0;
}


void *TconEncoderThrdFxn(void *arg)
{

	SysRunParamHandle  hSysRunParam = (SysRunParamHandle)arg;
	G2dCtrlHandle      hG2dCtrl     = hSysRunParam->hG2dCtrl;
	G2dParamHandle     hG2dParam    = &hSysRunParam->mG2dParam;

	VideoFrameHandle   hVideoFrameEncoder;
	MbxEncoderHandle   hMbxEncoder = hSysRunParam->hMbxEncoder;
	

	int                ret = 0, num = 0, np = 0;


	struct timeval	   tv;
	long long          timestamp_now, timestamp_save;
	char yuv_path[256];
	unsigned char *yuyv_buf = NULL;
	static int testNumber = 0;

#if 0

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

#endif
	printf("TconEncoderThrdFxn: start\n");
	
	hSysRunParam->hEncoderTcon = EncoderTconInit(&hG2dParam->mEncoderTconSetting);
	if(hSysRunParam->hEncoderTcon  == NULL)
	{
		dzlog_error("hSysRunParam->hEncoderTcon  == NULL, error!");
	}
	yuyv_buf = (unsigned char *)malloc(320 * 240 * 2);
	if(yuyv_buf == NULL)
	{
		dzlog_error("yuyv_buf == NULL, error!");
	}
	
	while(1)
	{
		//sem_wait(&hSysRunParam->sem);

		
		gettimeofday(&tv, NULL);
		timestamp_now = secs_to_msecs(tv.tv_sec, tv.tv_usec);
		printf("TconEncoderThrdFxn: the interval of two frames is %lld ms, np = %d\n", timestamp_now - timestamp_save, np++);
		timestamp_save = timestamp_now;

		ret = MBX_pend(hMbxEncoder->mbx_src2dst, (void **)&hVideoFrameEncoder);
		if(ret == MBX_OK)
		{
				printf("TconEncoderThrdFxn: np = %d\n", np);
			    if(np % 30 == 0)
				{
					sprintf(yuv_path, "320_240_1228v01_%d.yuv", num++);
					printf("TconEncoderThrdFxn: writeFile %s\n", yuv_path);
					// writeFile(yuv_path, hVideoFrameEncoder->buf, hVideoFrameEncoder->u32DataLen);

					yuv422p_to_yuyv_buf(hVideoFrameEncoder->buf, yuyv_buf, 320, 240);
					writeFile(yuv_path, yuyv_buf, hVideoFrameEncoder->u32DataLen);

			        ret = DealEncoderEvent(hSysRunParam, yuyv_buf, &hVideoFrameEncoder->u32DataLen);
				    if(ret < 0)
			     	{
							printf("TconEncoderThrdFxn: DealEncoderEvent failed\n");
							goto OUT;
					}
					else
					{
						printf("TconEncoderThrdFxn: DealEncoderEvent success\n");
						// memset(jpeg_path, 0, sizeof(jpeg_path));
						// sprintf(jpeg_path, "%u_%u_%u.jpeg",	hEncoderTcon->mEncodeParam.dst_width,
						// 	hEncoderTcon->mEncodeParam.dst_height, testNumber++);
						// printf("TconEncoderThrdFxn: writeFile %s\n", jpeg_path);
						// /*处理jpeg图片*/
						// writeFile(jpeg_path, hVideoFrameEncoder->buf, hVideoFrameEncoder->u32DataLen);

					}
				}

				ret = MBX_post(hMbxEncoder->mbx_dst2src, hVideoFrameEncoder, 0);
				if(ret != MBX_OK)
				{
					dzlog_warn("Has no valid mailbox to mbx_dst2src, Full");
				}
		}
		else
		{
			dzlog_warn("Has no valid mailbox from mbx_src2dst, Empty");
		}
		
	}

OUT:

	EncoderTconDeInit(hSysRunParam->hEncoderTcon);

}
