/*
 * Gadget.cpp
 *
 *  Created on: 2025年1月1日
 *      Author: 86150
 */


/*
 * hzhy_cal.c
 *
 *  Created on: Jan 17, 2022
 *      Author: ZhaoBinBin
 */

#include"Gadget.h"
#include "zlog.h"


/*
 *
 */
uint64_t HzhyGetNowUs()
{
    struct timespec time = {0, 0};
    clock_gettime(CLOCK_MONOTONIC, &time);
    return (uint64_t)time.tv_sec * 1000000 + (uint64_t)time.tv_nsec / 1000; /* microseconds */
}


/*
 *
 */
void HzhyShowCurrentDate()
{
	//For test
	 time_t now = time(NULL);

	 // 将当前时间转换为 tm 结构
	 struct tm *tm_info = localtime(&now);

	 dzlog_info("currentData: %04d-%02d-%02d %02d:%02d:%02d\n",
				tm_info->tm_year + 1900, // 年份（从1900年开始计数）
				tm_info->tm_mon + 1,     // 月份（0-11，需要加1）
				tm_info->tm_mday,        // 日期
				tm_info->tm_hour,        // 小时
				tm_info->tm_min,         // 分钟
				tm_info->tm_sec);        // 秒钟
}


/*
 *
 */
void *HzhyMalloc(uint32_t len)
{
	void *base;

	base = malloc(len);
	if(base == NULL)
	{
		printf("Failed to malloc!");
		return NULL;
	}
	memset(base, 0, len);

	return base;
}



/******************************************************************
 * 函数:	void DumpAddrLen(unsigned char *addr,unsigned int byte)
 * 描述:	打印指定位置数据
 * 参数:	[in]	addr	 地址
 *      [in]	byte	 字节长度
 * 返回:	无
 ******************************************************************/
void DumpAddrLen(unsigned char *addr,unsigned int byte)
{
	int iloop;
	int realByte = (byte/4*4);

	printf("%p\n", addr);

	printf("           | 00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F\r\n");
	printf("------------------------------------------------------------\r\n");
	iloop = realByte/16+((realByte%16)?1:0);

	for(int i = 0;i < iloop;i++)
	{
		int loopbyte = (byte-i*16 > 16)?16:(byte-i*16);
		//printf("loopbyte = %d\n",loopbyte);ARGV_WR_OFF_POS
		//printf("0x%08X | ",addr+i*16);
		printf("0x%08X | ",addr+i*16);
		for(int j = 0;j < loopbyte;j++)
		{
			printf("%02X ", *(addr+i*16+j));//%02x     格式控制: 以十六进制输出,2为指定的输出字段的宽度.如果位数小于2,则左端补0
		}
		printf("\r\n");
	}
}


/*
 *
 */
void HzhyGadgetPopen(char *cmd, char *value, uint16_t len)
{
	FILE *fp;

	fp = popen(cmd, "r");
	if (fp == NULL)
	{
		value = NULL;
		printf("Failed to run command\n");
		pclose(fp);
		return;
	}

	if(fgets(value, len, fp) == NULL)
	{
		value = NULL;
		printf("Failed to fgets\n");
		pclose(fp);
		return;
	}


	/*去掉回车*/
	for(int i = 0; i < len; i++)
	{
		if(value[i] == '\n')
		{
			value[i] = '\0';
			break;
		}
	}

	pclose(fp);
}


/*
 *
 */
int createFile(const char* fileName)
{
	FILE * fp = NULL;
	if( fileName == NULL)
		return (-1);

	fp = fopen(fileName, "wb+"); // 必须确保是以 二进制写入的形式打开

	if( NULL == fp )
	{
		printf("fopen failed errno = %d, strerror(errno) = %s", errno, strerror(errno));
		return (-1);
	}
	fclose(fp);
	fp = NULL;

	return 0;
}

/******************************************************************
 * 函数:	int writeFile(const char* fileName, void* _buf, int _bufLen)
 * 描述:	将指定位置的数据长写入到文件
 * 参数:	[in]	fileName	 文件名称
 *      [in]	_buf	     起始地址
 *      [in]	_bufLen	     字节长度
 * 返回:	0	-	成功
 * 		<0	-	失败
 ******************************************************************/
int writeFile(const char* fileName, void* _buf, uint32_t _bufLen)
{
    if (_buf == NULL || _bufLen == 0 || fileName == NULL)
    {
        fprintf(stderr, "Invalid parameters provided.\n");
        return -1;
    }

    FILE* fp = fopen(fileName, "ab+");
    if (fp == NULL)
    {
        fprintf(stderr, "fopen failed: errno = %d, strerror(errno) = %s\n", errno, strerror(errno));
        return -1;
    }

    size_t written = fwrite(_buf, 1, _bufLen, fp); // Ensure to write the correct amount
    if (written != _bufLen)
    {
        fprintf(stderr, "fwrite failed: written = %zu, expected = %u\n", written, _bufLen);
        fclose(fp);
        return -1;
    }

    fflush(fp); // Ensure all data is written to disk
    fclose(fp);

    return 0;
}


/*
 *
 */
int file_exists(char *filename)
{
   return (access(filename, F_OK) == 0);
}


