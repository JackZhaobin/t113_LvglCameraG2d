//TconEncoderModule.h

#ifndef INCLUDE_MODULE_TCONENCODERMODULE_H_
#define INCLUDE_MODULE_TCONENCODERMODULE_H_


#include <stdio.h>
#include <cdx_log.h>
#include <stdlib.h>
#include <string.h>
#include "vencoder.h"
#include <sys/time.h>
#include <time.h>
#include <memoryAdapter.h>


#define ALIGN_16B(x) (((x) + (15)) & ~(15))

typedef struct EncodeParamObj{
    char        intput_file[256];
    char        output_file[256];

    VENC_PIXEL_FMT input_format;
    unsigned int encode_frame_num;
    unsigned int encode_format;

    unsigned int src_size;
    unsigned int dst_size;

    unsigned int src_width;
    unsigned int src_height;
    unsigned int dst_width;
    unsigned int dst_height;

    int bit_rate;
    int frame_rate;
    int maxKeyFrame;
}EncodeParamObj, *EncodeParamHandle;

typedef struct _tagEncoderTconObj{
	VencBaseConfig baseConfig;
    VencAllocateBufferParam bufferParam;
    VideoEncoder *pVideoEnc = NULL;
    VencHeaderData sps_pps_data;
    VencH264Param h264Param;
    VencInputBuffer inputBuffer;
    VencOutputBuffer outputBuffer;
    EXIFInfo exifinfo;

	EncodeParamObj mEncodeParam;


}EncoderTconObj, *EncoderTconHandle;



/*
 *
 */
EncoderTconHandle EncoderTconInit(EncoderTconSettingHandle hEncoderTconSetting);


/*
 *
 */
void EncoderTconDeInit(EncoderTconHandle hEncoderTcon);

#endif