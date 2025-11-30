/*
 * MbxMsModule.h
 *
 *  Created on: 2025年1月12日
 *      Author: 86150
 */

#ifndef INCLUDE_MODULE_MBXMSGMODULE_H_
#define INCLUDE_MODULE_MBXMSGMODULE_H_


#include"Mbx.h"

typedef enum _tagCapDataTypeObj{
	CAP_DATA_USB = 0,
	CAP_DATA_DVP  = 1,
}eCAP_DATA_TYPE;


/*
 *
 */
typedef struct	_tagVideoFrameObj
{

#define HZHY_SOCKET_MAX_LEN      (320*240*4)     //buf最大数据长度 1024*600*4 = 

	unsigned int 	 u32DataLen;                 //buf有效数据长度
	char 			 buf[HZHY_SOCKET_MAX_LEN];   //buf缓冲区
	eCAP_DATA_TYPE   capDataType;                 //数据类型


}VideoFrameObj, *VideoFrameHandle;


/*
 *
 */
typedef struct _tagMbxVideoMsgObj
{
#define MBX_VIDEO_MSG_NUM (16)

	MBX_Handle	mbx_src2dst;
	MBX_Handle	mbx_mid;
	MBX_Handle	mbx_dst2src;

} MbxVideoObj, *MbxVideoHandle;


typedef struct _tagMbxEncoderMsgObj
{
#define MBX_ENCODER_MSG_NUM (16)

	MBX_Handle	mbx_src2dst;
	MBX_Handle	mbx_mid;
	MBX_Handle	mbx_dst2src;

} MbxEncoderObj, *MbxEncoderHandle;



/******************************************************************
 * 函数:MbxVideoHandle VideoMsgBufCreate(unsigned int MbxNumb)
 * 描述:	初始化节点网络传输邮箱
 * 参数:	[in]	MbxNumb	         邮箱个数
 * 返回:	节点网络传输邮箱指针
 ******************************************************************/
MbxVideoHandle VideoMsgBufCreate(unsigned int MbxNumb);



/******************************************************************
 * 函数:MbxEncoderHandle EncoderMsgBufCreate(unsigned int MbxNumb)
 * 描述:	初始化节点网络传输邮箱
 * 参数:	[in]	MbxNumb	         邮箱个数
 * 返回:	节点网络传输邮箱指针
 ******************************************************************/

MbxEncoderHandle EncoderMsgBufCreate(unsigned int MbxNumb);



#endif /* INCLUDE_MODULE_MBXMSGMODULE_H_ */
