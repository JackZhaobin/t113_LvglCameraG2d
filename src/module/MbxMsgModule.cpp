/*
 * MbxMsg.cpp
 *
 *  Created on: 2025年1月12日
 *      Author: 86150
 */


/*
 * HzhyMsg.cpp
 *
 *  Created on: Feb 16, 2023
 *      Author: howard
 */


#include "Global.h"
#include "MbxMsgModule.h"


/******************************************************************
 * 函数:SocketFrameHandle InitSockFrameNode()
 * 描述:	初始化socket节点
 * 返回:	socket节点指针
 ******************************************************************/
VideoFrameHandle VideoMsgFrameNodeCreate()
{
	VideoFrameHandle hVideoFrame;

	// Allocate
	hVideoFrame= (VideoFrameHandle)malloc(sizeof(VideoFrameObj));
	if(hVideoFrame == NULL)
	{
		dzlog_error("Fail to allocate mailbox data node\n");
		return NULL;
	}

	// Initialize
	memset(hVideoFrame, 0x0, sizeof(VideoFrameObj));
	hVideoFrame->u32DataLen = 0;




	return hVideoFrame;
}


/******************************************************************
 * 函数:MbxSocketHandle InitMsgSocket(unsigned int MbxNumb)
 * 描述:	初始化节点网络传输邮箱
 * 参数:	[in]	MbxNumb	         邮箱个数
 * 返回:	节点网络传输邮箱指针
 ******************************************************************/
MbxVideoHandle VideoMsgBufCreate(unsigned int MbxNumb)
{
	unsigned int				i;
	MbxVideoHandle 	hMbxVideo;

	// Clear
	hMbxVideo = (MbxVideoHandle)malloc(sizeof(MbxVideoObj));
	memset(hMbxVideo, 0x0, sizeof(MbxVideoObj));

	// Create mailbox
	hMbxVideo->mbx_src2dst = MBX_create(MbxNumb);
	hMbxVideo->mbx_mid = MBX_create(MbxNumb);
	hMbxVideo->mbx_dst2src = MBX_create(MbxNumb);
	if((hMbxVideo->mbx_src2dst == NULL) || (hMbxVideo->mbx_mid== NULL) ||(hMbxVideo->mbx_dst2src == NULL))
	{
		dzlog_error("Fail to allocate mailbox");
		SAFT_FREE(hMbxVideo);
		return NULL;
	}

	dzlog_info("Begin to initialize mailbox pipe");
	for(i=0; i< MbxNumb; i++)
	{
		VideoFrameHandle hVideoFrame = VideoMsgFrameNodeCreate();
		if(hVideoFrame == NULL)
		{
			dzlog_error("Fail to allocate mailbox data node\n");
			SAFT_FREE(hVideoFrame);
			return NULL;
		}

		MBX_post(hMbxVideo->mbx_dst2src, hVideoFrame, 0);
	}

	i =  MBX_getActiveEntity(hMbxVideo->mbx_dst2src);

	dzlog_info("MBX_getActiveEntity(hMbxVideo->mbx_dst2src) num = %d", i);

	return hMbxVideo;
}


/******************************************************************
 * 函数:int MsgSocketBufInit(MbxSocketHandle 	hMbxSocket)
 * 描述:	清空目的邮箱
 * 参数:	[in]	hMbxSocket	 节点网络传输邮箱指针
 * 返回:	0	-	成功
 * 		<0	-	失败
 ******************************************************************/
int MsgVideoBufInit(MbxVideoHandle 	hMbxVideo)
{
	int u32MbxEntryNumb, s32Ret, iErrCode = -1;
	VideoFrameHandle hVideoFrame;

	u32MbxEntryNumb = MBX_getActiveEntity(hMbxVideo->mbx_src2dst);
	if(u32MbxEntryNumb)
	{
		printf("u32MbxEntryNumb = %d,  %s %d\n", u32MbxEntryNumb,  __FUNCTION__, __LINE__);

		for(int i = 0; i < u32MbxEntryNumb; i++)
		{
			s32Ret = MBX_pend(hMbxVideo->mbx_src2dst, (void**)(&hVideoFrame));
			if ((s32Ret != MBX_OK) || (hVideoFrame == NULL))
			{
				if(s32Ret == MBX_FLUSH)
				{
					dzlog_info( "ALG: mailbox have flushed, %s %d\n", __FUNCTION__, __LINE__);
					return iErrCode;
				}
				else
				{
					dzlog_error( "ALG: MBX_pend err, %s %d\n", __FUNCTION__, __LINE__);
					return iErrCode;
				}
			}
			else
			{
				// Send a capture frame to net send
				s32Ret = MBX_post(hMbxVideo->mbx_dst2src, (void*)hVideoFrame, 0);
				if (s32Ret !=  MBX_OK)
				{
					dzlog_error( "ALG: MBX_post err： Mailbox is full, %s %d\n", __FUNCTION__, __LINE__);
					return iErrCode;
				}
			}

		}

	}
	return 0;
}



/*
 *
 */

MbxEncoderHandle EncoderMsgBufCreate(unsigned int MbxNumb)
{
	unsigned int				i;
	MbxEncoderHandle 	hMbxEncoder;

	// Clear
	hMbxEncoder = (MbxEncoderHandle)malloc(sizeof(MbxEncoderObj));
	memset(hMbxEncoder, 0x0, sizeof(MbxEncoderObj));

	// Create mailbox
	hMbxEncoder->mbx_src2dst = MBX_create(MbxNumb);
	hMbxEncoder->mbx_mid = MBX_create(MbxNumb);
	hMbxEncoder->mbx_dst2src = MBX_create(MbxNumb);
	if((hMbxEncoder->mbx_src2dst == NULL) || (hMbxEncoder->mbx_mid == NULL) || (hMbxEncoder->mbx_dst2src == NULL))
	{
		dzlog_error("Fail to allocate mailbox");
		SAFT_FREE(hMbxEncoder);
		return NULL;
	}

	dzlog_info("Begin to initialize mailbox pipe");
	for(i=0; i< MbxNumb; i++)
	{
		VideoFrameHandle hVideoFrame = VideoMsgFrameNodeCreate();
		if(hVideoFrame == NULL)
		{
			dzlog_error("Fail to allocate mailbox data node\n");
			SAFT_FREE(hVideoFrame);
			return NULL;
		}

		MBX_post(hMbxEncoder->mbx_dst2src, hVideoFrame, 0);
	}

	i =  MBX_getActiveEntity(hMbxEncoder->mbx_dst2src);

	dzlog_info("MBX_getActiveEntity(hMbxEncoder->mbx_dst2src) num = %d", i);

	return hMbxEncoder;
}


