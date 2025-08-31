
#include "Global.h"
#include "VideoSyncModule.h"

/*
 *
 */
VideoSyncHandle VideoSyncCreate()
{
    VideoSyncHandle hVideoSync = NULL;
    hVideoSync = (VideoSyncHandle)malloc(sizeof(VideoSyncObj));
    if(hVideoSync == NULL)
    {
        dzlog_error("Failed to malloc hVideoSync");
        return NULL;
    }
    memset(hVideoSync, 0 ,sizeof(VideoSyncObj));

    if(pthread_mutex_init(&hVideoSync->fusion_mutex, NULL) != 0) {
        dzlog_error("Failed to init fusion_mutex");
        free(hVideoSync);
        return NULL;
    }
    
    if(pthread_cond_init(&hVideoSync->fusion_cond, NULL) != 0) {
        dzlog_error("Failed to init fusion_cond");
        pthread_mutex_destroy(&hVideoSync->fusion_mutex);
        free(hVideoSync);
        return NULL;
    }


    return hVideoSync;
}


/*
 *
 */
void VideoSyncDestroy(VideoSyncHandle hVideoSync)
{
    if(hVideoSync != NULL)
        free(hVideoSync);
}


/*
 * type  0:USB  1:DVP
 */
void FrameBufferInit(FrameBufferHandle hFrameBuffer, char *name) 
{
    memset(hFrameBuffer, 0, sizeof(FrameBufferObj));

	hFrameBuffer->write_idx = 0;
	hFrameBuffer->read_idx  = 0;
	hFrameBuffer->count     = 0;
	hFrameBuffer->bufferCnt = 0;
	strcpy(hFrameBuffer->name, name);
	
    pthread_mutex_init(&hFrameBuffer->mutex, NULL);
   
    // 预分配内存
    for (int i = 0; i < BUFFER_SIZE; i++) {
        hFrameBuffer->frames[i].type =  0;
        hFrameBuffer->frames[i].valid = 0;
		hFrameBuffer->frames[i].timestamp_ms = 0;
    }
}


/*
 *
 */
int VideoSyncInit(VideoSyncHandle hVideoSync)
{

    if(hVideoSync == NULL)
        return -1;

    

    FrameBufferHandle hFrameBuffer_A, hFrameBuffer_B;

    hFrameBuffer_A = &hVideoSync->usb_camera_buffer;
    hFrameBuffer_B = &hVideoSync->dvp_camera_buffer;

    FrameBufferInit(hFrameBuffer_A, "USB camera");//USB camera
    FrameBufferInit(hFrameBuffer_B, "DVP camera");//DVP camera

    return 0;
}  


/*
 *
 */
int VideoSyncDeinit(VideoSyncHandle hVideoSync)
{
    if(hVideoSync == NULL)
        return -1;

    FrameBufferHandle hFrameBuffer_A, hFrameBuffer_B;

    hFrameBuffer_A = &hVideoSync->usb_camera_buffer;
    hFrameBuffer_B = &hVideoSync->dvp_camera_buffer;

    /**/
    pthread_mutex_destroy(&hFrameBuffer_A->mutex);
    pthread_mutex_destroy(&hFrameBuffer_B->mutex);

    /*销毁锁*/
    pthread_cond_destroy(&hVideoSync->fusion_cond);
    pthread_mutex_destroy(&hVideoSync->fusion_mutex);

    return 0;
}


static long long secs_to_msecs(long secs, long usecs)
{
	long long msecs;

	msecs = ((long long)usecs) / 1000 + ((long long)secs) * 1000;

	return msecs;
}

// 向缓冲区写入帧数据
void VideoSyncWriteFrame(FrameBufferHandle buffer, unsigned char* data, uint32_t  dataLen, char type, pthread_cond_t *fusion_cond)
{
    static int totalCnt = 0;
    struct timeval     tv;
	static long long timestamp_before, timestamp_after;


    printf("VideoSyncWriteFrame 1  \n");

    gettimeofday(&tv, NULL);
    timestamp_before = secs_to_msecs(tv.tv_sec, tv.tv_usec);
    pthread_mutex_lock(&buffer->mutex);

    // 如果满，就直接退出
    if((buffer->write_idx +1)%BUFFER_SIZE == buffer->read_idx)
    {
        printf("VideoSyncWriteFrame 6\n");
        pthread_mutex_unlock(&buffer->mutex);
        gettimeofday(&tv, NULL);
        timestamp_after = secs_to_msecs(tv.tv_sec, tv.tv_usec);

        printf("VideoSyncWriteFrame: before= %lld ms, after = %lld ms, eclaps time = %d ms\n", timestamp_before,  timestamp_after, timestamp_after - timestamp_before );



        return;
    }

     printf("VideoSyncWriteFrame 2\n");

	// 处理单帧图像具体内容，不需要宽高信息
    FrameData* frame = &buffer->frames[buffer->write_idx];
    memcpy(frame->buf, data, dataLen);
    frame->timestamp_ms = get_timestamp_ms();
    frame->valid = 1;
	frame->type  = type;
	frame->len   = dataLen;

     printf("VideoSyncWriteFrame 3\n");
	
    buffer->count++;
    printf("name = %s, bufferCnt = %d, time = %ld ms, write_idx = %d, count = %d, totalCnt = %d\n", buffer->name, buffer->bufferCnt++, frame->timestamp_ms, buffer->write_idx, buffer->count,totalCnt++);

    // 更新写入索引，为下一步循环做准备
    buffer->write_idx = (buffer->write_idx + 1) % BUFFER_SIZE;

    pthread_mutex_unlock(&buffer->mutex);
    gettimeofday(&tv, NULL);
    timestamp_after = secs_to_msecs(tv.tv_sec, tv.tv_usec);

    printf("VideoSyncWriteFrame: before= %lld ms, after = %lld ms, eclaps time = %d ms\n", timestamp_before,  timestamp_after, timestamp_after - timestamp_before );



    printf("VideoSyncWriteFrame 4\n");
    // 通知融合线程有新数据
    pthread_cond_signal(fusion_cond);
    printf("VideoSyncWriteFrame 5\n");
}


// 获取当前时间戳(毫秒)
long long get_timestamp_ms() 
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long long)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

// 根据时间戳查找最接近的帧并标记为已消费
FrameData* find_and_consume_closest_frame(FrameBufferHandle buffer, long long target_timestamp) {


    pthread_mutex_lock(&buffer->mutex);
    
    if (buffer->count == 0) {
        pthread_mutex_unlock(&buffer->mutex);
        return NULL;
    }
    
    FrameData* closest_frame = NULL;
    //bool bFrameValid = false;
    int closest_idx = -1;
    long long min_diff = MAX_TIME_DIFF_MS;//35ms


    
    // 从读取位置开始查找最接近的帧
    for (int i = 0; i < buffer->count; i++) {
        int idx = (buffer->read_idx + i) % BUFFER_SIZE;
        FrameData* frame = &buffer->frames[idx];

        /*使用了 就需要更新connt*/
        if (!frame->valid) 
        {
            continue;
        }
        
        long long diff = abs(frame->timestamp_ms - target_timestamp);
        if (diff <= min_diff) {

            min_diff = diff;
            closest_frame = frame;
            closest_idx = idx;
            break;
        }
    }
    
    // 检查时间差是否在可接受范围内MAX_TIME_DIFF_MS
   // if (closest_frame && min_diff > MAX_TIME_DIFF_MS) {
//    if (closest_frame && min_diff > MAX_TIME_DIFF_MS) 
//    {
//         closest_frame = NULL;
//     }
    
    pthread_mutex_unlock(&buffer->mutex);
    return closest_frame;
}

// 清理旧帧（清理时间戳早于指定时间的帧）
void cleanup_old_frames(FrameBufferHandle buffer, long long current_time, int ms_num) {
    pthread_mutex_lock(&buffer->mutex);
    
    // 清理超过100ms的旧帧
    //long long threshold_time = current_time - 100;
    long long threshold_time = current_time - ms_num;
    
    while (buffer->count > 0) {
        FrameData* oldest_frame = &buffer->frames[buffer->read_idx];
        
        if (oldest_frame->valid && oldest_frame->timestamp_ms <= threshold_time) {
            // 标记为无效并移动读指针
            oldest_frame->valid = 0;
            buffer->read_idx = (buffer->read_idx + 1) % BUFFER_SIZE;
            buffer->count--;
            printf("Cleaned old frame: timestamp=%lld, age=%lld ms\n", 
                   oldest_frame->timestamp_ms, current_time - oldest_frame->timestamp_ms);
        } else {
            break; // 遇到还不够旧的帧就停止
        }
    }
    
    pthread_mutex_unlock(&buffer->mutex);
}
