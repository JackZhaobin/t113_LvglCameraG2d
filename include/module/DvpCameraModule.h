/*
 * DvpCameraModule.h
 *
 *  Created on: 2024年12月27日
 *      Author: 86150
 */

#ifndef INCLUDE_MODULE_DVPCAMERAMODULE_H_
#define INCLUDE_MODULE_DVPCAMERAMODULE_H_


#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/time.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <time.h>
#include <linux/videodev2.h>
#include <pthread.h>
#include <semaphore.h>
#include <ctype.h>
#include <errno.h>
#include <stdio.h>


/*
 *
 */
struct buffer
{
	void          *start[3];
	unsigned int   length[3];
	int            fd[3];
};


/*
 *
 */
typedef struct DvpCameraParamObj_ {
	int camera_index;
	int videofd;
	unsigned char isDefault;
	int driver_type;
	int sensor_type;
	int ispId;
	int ispGain;
	int ispExp;
	int sensorGain;
	int sensorExp;

	int photo_type;
	int photo_num;
	char save_path[64];
	struct buffer *buffers;
	int buf_count;
	int nplanes;
	unsigned int win_width;
	unsigned int win_height;
	unsigned int fps;
	unsigned int pixelformat;
	//ConverFunc ToRGB24;
	enum v4l2_memory memory;

	/*hzhy add 2025-03-09*/
	//struct v4l2_buffer buf;

} DvpCameraParamObj, *DvpCameraParamHandle;


/*
 *
 */
DvpCameraParamHandle DvpCameraInit();


/*
 *
 */
long long secs_to_msecs(long secs, long usecs);


/*
 *
 */
int capture_photo(DvpCameraParamHandle camera);



/*
 *
 */
int DvpCameraStreamOn(DvpCameraParamHandle hCameraParam);


/*
 *
 */
int DvpCameraDeInit(DvpCameraParamHandle hCameraParam);

#endif /* INCLUDE_MODULE_DVPCAMERAMODULE_H_ */
