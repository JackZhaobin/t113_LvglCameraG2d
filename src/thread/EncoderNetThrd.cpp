//EncoderNetThrd.cpp
#include "Global.h"
#include "EncoderNetThrd.h"
#include "App.h"

void *EncoderNetThrdFxn(void *arg)
{

	SysRunParamHandle  hSysRunParam = (SysRunParamHandle)arg;
	

	VideoFrameHandle   hVideoFrame;
	MbxEncoderHandle   hMbxEncoder = hSysRunParam->hMbxEncoder;

	int num = 0, ret;
    while(1)
    {
		ret = MBX_pend(hMbxEncoder->mbx_src2dst, (void **)&hVideoFrame);
		if(ret == MBX_OK)
		{


		    /*处理jpeg图片*/

			

			ret = MBX_post(hMbxEncoder->mbx_dst2src, hVideoFrame, 0);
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