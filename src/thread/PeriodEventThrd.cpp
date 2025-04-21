/*
 * PeriodEventThrd.cpp
 *
 *  Created on: 2025年1月1日
 *      Author: 86150
 */
#include"Global.h"
#include"App.h"


/*
 *
 */
void *PeriodEventThrdFxn(void *arg)
{


	SysRunParamHandle  hSysRunParam = (SysRunParamHandle)arg;
	MbxVideoHandle     hMbxVideo    = hSysRunParam->hMbxVideo;
	G2dParamHandle     hG2dParam    = &hSysRunParam->mG2dParam;
	G2dCtrlHandle        hG2dCtrl   = hSysRunParam->hG2dCtrl;


	VideoFrameHandle   hVideoFrame;
	eCAP_DATA_TYPE     capDataType;
	int                num, ret, cnt = 0, flag = 0;

	struct timespec    start, end; // 定义起始和结束时间
	double             elapsed_time;


	/*获取G2D 参数*/
	GetG2dConfigParam(hG2dParam);


	//G2dCtrlInit(hG2dCtrl, &hG2dParam->mG2dModeSetting[0]);
	G2dCtrlInit(&hG2dCtrl->mG2dFeature[G2D_CTRL_USB_CAMERA], &hG2dParam->mG2dModeSetting[G2D_JSON_USB_CAMERA]);


	//system("rm -rf g2d_1024_600_rgb.bin");
	dzlog_info("step into  PeriodEventThrdFxn loop");

	while(1)
	{

		ret = MBX_pend(hMbxVideo->mbx_src2dst, (void **)&hVideoFrame);
		if(ret == MBX_OK)
		{

			clock_gettime(CLOCK_MONOTONIC, &start);
			/*   */

			//memcpy(hG2dCtrl->src_ion.virt_addr, hVideoFrame->buf, hVideoFrame->u32DataLen);


			capDataType = hVideoFrame->capDataType;
			//memcpy(hG2dCtrl->  src_ion.virt_addr, hVideoFrame->buf, hVideoFrame->u32DataLen);
			memcpy(hG2dCtrl->mG2dFeature[capDataType].src_ion.virt_addr, hVideoFrame->buf, hVideoFrame->u32DataLen);
			G2dCtrlBlt(hG2dCtrl, (eG2D_CTRL_CAMERA_TYPE)capDataType);

			clock_gettime(CLOCK_MONOTONIC, &end);
			elapsed_time = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;



			//if(cnt++ % 100 == 0)
			{
				//G2dCtrlBlt take times: 0.003006750s, cnt = 657  平均耗时大约3ms 效率比较高
				dzlog_info("G2dCtrlBlt take times: %.9fs, cnt = %d", elapsed_time, cnt++);
			}

			/*会导致延时  会出现无法正常消费的情况*/

			if(cnt % 100 == 0)
			{
				writeFile("g2d_1024_600_rgb_20250112v01.bin", hG2dCtrl->mG2dFeature[capDataType].dst_ion.virt_addr, 1024*600*3);
			}



			/*  */

			/*释放资源*/
			ret = MBX_post(hMbxVideo->mbx_dst2src, hVideoFrame, 0);
			if(ret != MBX_OK)
			{
				dzlog_warn("Has no valid mailbox to mbx_src2dst, Full");
			}
		}
		else
		{
			dzlog_warn("Has no valid mailbox from mbx_dst2src, Empty");
		}




		//sleep(1);

	}

	return NULL;
}
