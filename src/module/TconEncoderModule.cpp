#include "Global.h"
#include "TconEncoderModule.h"


int return_format(char *short_name)
{
    if (strcmp(short_name, "YU12") == 0) {
        return VENC_PIXEL_YUV420P;
    } else if (strcmp(short_name, "YV12") == 0) {
        return VENC_PIXEL_YVU420P;
    } else if (strcmp(short_name, "YUV420") == 0) {
        return VENC_PIXEL_YUV420P;
    } else if (strcmp(short_name, "NV12") == 0) {
        return VENC_PIXEL_YUV420SP;
    } else if (strcmp(short_name, "NV21") == 0) {
        return VENC_PIXEL_YVU420SP;
    } else if (strcmp(short_name, "YUYV") == 0) {
        return VENC_PIXEL_YUYV422;
    } else {
        return -1;
    }
}

/*
 *
 */
void InitJpegExif(EXIFInfo *exifinfo)
{
    exifinfo->ThumbWidth = 640;
    exifinfo->ThumbHeight = 480;

    strcpy((char*)exifinfo->CameraMake,        "allwinner make test");
    strcpy((char*)exifinfo->CameraModel,        "allwinner model test");
    strcpy((char*)exifinfo->DateTime,         "2014:02:21 10:54:05");
    strcpy((char*)exifinfo->gpsProcessingMethod,  "allwinner gps");

    exifinfo->Orientation = 0;

    exifinfo->ExposureTime.num = 2;
    exifinfo->ExposureTime.den = 1000;

    exifinfo->FNumber.num = 20;
    exifinfo->FNumber.den = 10;
    exifinfo->ISOSpeed = 50;

    exifinfo->ExposureBiasValue.num= -4;
    exifinfo->ExposureBiasValue.den= 1;

    exifinfo->MeteringMode = 1;
    exifinfo->FlashUsed = 0;

    exifinfo->FocalLength.num = 1400;
    exifinfo->FocalLength.den = 100;

    exifinfo->DigitalZoomRatio.num = 4;
    exifinfo->DigitalZoomRatio.den = 1;

    exifinfo->WhiteBalance = 1;
    exifinfo->ExposureMode = 1;

    exifinfo->enableGpsInfo = 1;

    exifinfo->gps_latitude = 23.2368;
    exifinfo->gps_longitude = 24.3244;
    exifinfo->gps_altitude = 1234.5;

    exifinfo->gps_timestamp = (long)time(NULL);

    strcpy((char*)exifinfo->CameraSerialNum,  "123456789");
    strcpy((char*)exifinfo->ImageName,  "exif-name-test");
    strcpy((char*)exifinfo->ImageDescription,  "exif-descriptor-test");
}




EncoderTconHandle EncoderTconInit(EncoderTconSettingHandle hEncoderTconSetting)
{

	EncoderTconHandle hEncoderTcon = NULL;

	EncodeParamHandle hEncodeParam = NULL;
	VencBaseConfig *hBaseConfig    = NULL;
    VencAllocateBufferParam *hBufferParam = NULL;

	
	hEncoderTcon = (EncoderTconHandle)malloc(sizeof(EncoderTconObj));
	if(hEncoderTcon == NULL)
	{
		dzlog_error("Failed to malloc system!");
	}
	memset(hEncoderTcon, 0, sizeof(EncoderTconObj));


	hEncodeParam = &hEncoderTcon->mEncodeParam;
	hBaseConfig  = &hEncoderTcon->baseConfig;
	hBufferParam = &hEncoderTcon->bufferParam;

	hEncodeParam->bit_rate = 4*1024*1024;
	hEncodeParam->frame_rate = 60;
	hEncodeParam->maxKeyFrame = 15;

	hEncodeParam->encode_format = VENC_CODEC_JPEG;

	// hEncodeParam->input_format = VENC_PIXEL_YUV422SP;
	hEncodeParam->input_format = VENC_PIXEL_YUYV422;
	hEncodeParam->src_width = 320;
	hEncodeParam->src_height = 240;
	hEncodeParam->dst_width  = 320;
	hEncodeParam->dst_height = 240;

	if(hEncoderTconSetting!=NULL)
	{
		hEncodeParam->src_width  = hEncoderTconSetting->src_width;
		hEncodeParam->src_height = hEncoderTconSetting->src_height;
		hEncodeParam->dst_width  = hEncoderTconSetting->dst_width;
		hEncodeParam->dst_height = hEncoderTconSetting->dst_height;

		if(hEncoderTconSetting->src_format == 0)
		{
			// hEncodeParam->input_format = VENC_PIXEL_YUV422SP;
			hEncodeParam->input_format = VENC_PIXEL_YUYV422;
		}
		else
		{
			// hEncodeParam->input_format = VENC_PIXEL_YVU422SP;
			hEncodeParam->input_format = VENC_PIXEL_YUYV422;
		}
	}


	/* h264 param */
	memset(&hEncoderTcon->h264Param, 0, sizeof(hEncoderTcon->h264Param));
	hEncoderTcon->h264Param.bEntropyCodingCABAC = 1;
	hEncoderTcon->h264Param.nBitrate = hEncodeParam->bit_rate;
	hEncoderTcon->h264Param.nFramerate = hEncodeParam->frame_rate;
	hEncoderTcon->h264Param.nCodingMode = VENC_FRAME_CODING;

	hEncoderTcon->h264Param.nMaxKeyInterval = hEncodeParam->maxKeyFrame;
	hEncoderTcon->h264Param.sProfileLevel.nProfile = VENC_H264ProfileMain;
	hEncoderTcon->h264Param.sProfileLevel.nLevel = VENC_H264Level31;
	hEncoderTcon->h264Param.sQPRange.nMinqp = 10;
	hEncoderTcon->h264Param.sQPRange.nMaxqp = 40;

	
	hEncoderTcon->pVideoEnc = VideoEncCreate(hEncodeParam->encode_format);
	if(!hEncoderTcon->pVideoEnc)
	{
        dzlog_error(" create encoder failed");
	}


    /* set param */
    int vbvSize = 2*1024*1024;
    VideoEncSetParameter(hEncoderTcon->pVideoEnc, VENC_IndexParamSetVbvSize, &vbvSize);

	
	if(hEncoderTcon->mEncodeParam.encode_format == VENC_CODEC_JPEG)
	{
		   InitJpegExif(&hEncoderTcon->exifinfo);
		   int quality = 90;
		   int jpeg_mode = 1;
		   VencJpegVideoSignal vs;
		   vs.src_colour_primaries = VENC_YCC;
		   vs.dst_colour_primaries = VENC_BT601;
		   VideoEncSetParameter(hEncoderTcon->pVideoEnc, VENC_IndexParamJpegQuality, &quality);
		   VideoEncSetParameter(hEncoderTcon->pVideoEnc, VENC_IndexParamJpegEncMode, &jpeg_mode);
		   VideoEncSetParameter(hEncoderTcon->pVideoEnc, VENC_IndexParamJpegVideoSignal, &vs);
	
		   if(1 == jpeg_mode)
		   {
			   int jpeg_biteRate = 12*1024*1024;
			   int jpeg_frameRate = 30;
			   VencBitRateRange bitRateRange;
			   bitRateRange.bitRateMax = 14*1024*1024;
			   bitRateRange.bitRateMin = 10*1024*1024;
	
			   VideoEncSetParameter(hEncoderTcon->pVideoEnc, VENC_IndexParamBitrate, &jpeg_biteRate);
			   VideoEncSetParameter(hEncoderTcon->pVideoEnc, VENC_IndexParamFramerate, &jpeg_frameRate);
			   VideoEncSetParameter(hEncoderTcon->pVideoEnc, VENC_IndexParamSetBitRateRange, &bitRateRange);
		   }
	}
	else if(hEncoderTcon->mEncodeParam.encode_format == VENC_CODEC_H264)
	{
		   dzlog_error(" cannot exec VENC_CODEC_H264 failed");
	}



	 /* encoder init */
    memset(hBaseConfig, 0, sizeof(VencBaseConfig));
    memset(hBufferParam, 0 ,sizeof(VencAllocateBufferParam));

	hBaseConfig->memops = MemAdapterGetOpsS();
    if(hBaseConfig->memops == NULL){
        dzlog_error(" MemAdapterGetOpsS failed");
        if(hEncoderTcon->pVideoEnc)
            VideoEncDestroy(hEncoderTcon->pVideoEnc);
       
        return NULL;
    }
    CdcMemOpen(hBaseConfig->memops);
    hBaseConfig->nInputWidth= hEncodeParam->src_width;
    hBaseConfig->nInputHeight = hEncodeParam->src_height;
    hBaseConfig->nStride = ALIGN_16B(hEncodeParam->src_width);

    hBaseConfig->nDstWidth = hEncodeParam->dst_width;
    hBaseConfig->nDstHeight = hEncodeParam->dst_height;

    hBaseConfig->eInputFormat = hEncodeParam->input_format;

	if(hEncodeParam->input_format == VENC_PIXEL_YUYV422 || hEncodeParam->input_format == VENC_PIXEL_YUV422SP){
        hBufferParam->nSizeY = ALIGN_16B(hBaseConfig->nInputWidth)*ALIGN_16B(hBaseConfig->nInputHeight)*2+1024;
        hBufferParam->nBufferNum = 4;
    }else{
	    hBufferParam->nSizeY = ALIGN_16B(hBaseConfig->nInputWidth)*ALIGN_16B(hBaseConfig->nInputHeight)+1024;
	    hBufferParam->nSizeC = ALIGN_16B(hBaseConfig->nInputWidth)*ALIGN_16B(hBaseConfig->nInputHeight)/2+1024;
	    hBufferParam->nBufferNum = 4;
    }

	if(VideoEncInit(hEncoderTcon->pVideoEnc, hBaseConfig) != 0)
	{
        dzlog_error(" VideoEncInit failed");
        if(hEncoderTcon->pVideoEnc)
            VideoEncDestroy(hEncoderTcon->pVideoEnc);
      
        return NULL;
    }


	if(hEncoderTcon->mEncodeParam.encode_format == VENC_CODEC_H264)
	{
        /*do nothing*/
	}


	/* alloc input buffer */
	AllocInputBuffer(hEncoderTcon->pVideoEnc, hBufferParam);


	return  hEncoderTcon;

}




void EncoderTconDeInit(EncoderTconHandle hEncoderTcon)
{
	ReleaseAllocInputBuffer(hEncoderTcon->pVideoEnc);

	if(hEncoderTcon->pVideoEnc != NULL)
	{
		VideoEncDestroy(hEncoderTcon->pVideoEnc);
	}
	hEncoderTcon->pVideoEnc = NULL;

	if(hEncoderTcon->baseConfig.memops)
        CdcMemClose(hEncoderTcon->baseConfig.memops);
}


