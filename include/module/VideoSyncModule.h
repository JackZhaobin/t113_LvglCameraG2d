//VideoSyncModule.h

#ifndef INCLUDE_MODULE_VIDEOSYNCMODULE_H_
#define INCLUDE_MODULE_VIDEOSYNCMODULE_H_


#include <stdio.h>

#define BUFFER_SIZE 10
#define MAX_TIME_DIFF_MS 35  // 最大时间差35ms 原来值为50ms
// 帧数据结构
typedef struct {
    unsigned char buf[1024*600*2];   // 图像数据
    //unsigned char buf[10];
    unsigned long int len;
    char          type;
    long long     timestamp_ms;      // 时间戳(毫秒)
    int           valid;             // 数据有效标志
  
    
} FrameData;


// 循环缓冲区结构
typedef struct FrameBufferObj{
    FrameData frames[BUFFER_SIZE];
    int write_idx;          // 写入索引
    int read_idx;           // 读取索引
    int count;              // 当前有效帧数量
    int bufferCnt;          // 只是为了不断累加计数
	char name[128];

    pthread_mutex_t mutex;  // 互斥锁
} FrameBufferObj, *FrameBufferHandle;


typedef struct _tagVideoSyncObj{

	FrameBufferObj  usb_camera_buffer;
	FrameBufferObj  dvp_camera_buffer;
	

    pthread_cond_t  fusion_cond ;
	pthread_mutex_t fusion_mutex;


    /*不可以初始化*/
    //pthread_cond_t  fusion_cond  = PTHREAD_COND_INITIALIZER;
	//pthread_mutex_t fusion_mutex = PTHREAD_MUTEX_INITIALIZER;

}VideoSyncObj, *VideoSyncHandle;


/*
 *
 */
VideoSyncHandle VideoSyncCreate();


/*
 *
 */
void VideoSyncDestroy(VideoSyncHandle hVideoSync);


/*
 *
 */
int VideoSyncInit(VideoSyncHandle hVideoSync);


/*
 *
 */
int VideoSyncDeinit(VideoSyncHandle hVideoSync);


/*
 *
 */
void VideoSyncWriteFrame(FrameBufferHandle buffer, unsigned char* data, uint32_t  dataLen, char type, pthread_cond_t *fusion_cond, pthread_mutex_t *fusion_mutex);




/*
 * 获取当前时间戳(毫秒)
 */
 long long get_timestamp_ms();


/*
 *
 */
FrameData* find_and_consume_closest_frame(FrameBufferHandle buffer, long long target_timestamp) ;


/*
 * 查找最新时间的帧（时间戳最大的帧）并标记为已消费
 */
FrameData* find_and_consume_latest_frame(FrameBufferHandle buffer);


/*
 *
 */
void cleanup_old_frames(FrameBufferHandle buffer, long long current_time, int ms_num) ;

#endif