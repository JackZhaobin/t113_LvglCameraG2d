//EncoderNetThrd.cpp
#include "Global.h"
#include "EncoderNetThrd.h"
#include "App.h"
#include "Gadget.h"

void *EncoderNetThrdFxn(void *arg)
{

	SysRunParamHandle  hSysRunParam = (SysRunParamHandle)arg;
	

	VideoFrameHandle   hVideoFrameEncoder;
	MbxEncoderHandle   hMbxEncoder = hSysRunParam->hMbxEncoder;
	EncoderTconHandle  hEncoderTcon = hSysRunParam->hEncoderTcon;

	int ret;
	static int testNumber = 0;
	char jpeg_path[256];	
	printf("EncoderNetThrdFxn: start\n");
    while(1)
    {
		ret = MBX_pend(hMbxEncoder->mbx_mid, (void **)&hVideoFrameEncoder);
		if(ret == MBX_OK)
		{

			sprintf(jpeg_path, "%u_%u_%u.jpeg",	hEncoderTcon->mEncodeParam.dst_width,
											 hEncoderTcon->mEncodeParam.dst_height, testNumber++);
		    /*处理jpeg图片*/

			writeFile(jpeg_path, hVideoFrameEncoder->buf, hVideoFrameEncoder->u32DataLen);

			ret = MBX_post(hMbxEncoder->mbx_dst2src, hVideoFrameEncoder, 0);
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

}