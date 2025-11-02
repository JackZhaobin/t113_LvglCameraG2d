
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
void VideoSyncWriteFrame(FrameBufferHandle buffer, unsigned char* data, uint32_t  dataLen, char type, pthread_cond_t *fusion_cond, pthread_mutex_t *fusion_mutex)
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
    // 优化：在持有 fusion_mutex 时发送信号，避免竞态条件
    // 这确保了条件变量的信号发送与等待端使用相同的互斥锁保护
    if (fusion_mutex != NULL) {
        pthread_mutex_lock(fusion_mutex);
        pthread_cond_signal(fusion_cond);
        pthread_mutex_unlock(fusion_mutex);
    } else {
        // 向后兼容：如果没有提供 fusion_mutex，仍然发送信号（不推荐）
        pthread_cond_signal(fusion_cond);
    }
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

// 查找最新时间的帧（时间戳最大的帧）并标记为已消费
FrameData* find_and_consume_latest_frame(FrameBufferHandle buffer) {

    pthread_mutex_lock(&buffer->mutex);
    
    if (buffer->count == 0) {
        pthread_mutex_unlock(&buffer->mutex);
        return NULL;
    }
    
    FrameData* latest_frame = NULL;
    int latest_idx = -1;
    long long max_timestamp = 0;  // 初始化为0，确保能找到时间戳更大的帧
    
    // 遍历所有有效帧，找到时间戳最大的帧
    for (int i = 0; i < buffer->count; i++) {
        int idx = (buffer->read_idx + i) % BUFFER_SIZE;
        FrameData* frame = &buffer->frames[idx];

        // 跳过无效帧
        if (!frame->valid) 
        {
            continue;
        }
        
        // 找到时间戳最大的帧
        if (frame->timestamp_ms > max_timestamp) {
            max_timestamp = frame->timestamp_ms;
            latest_frame = frame;
            latest_idx = idx;
        }
    }
    
    // 检查是否找到有效帧
    if (latest_frame == NULL) {
        pthread_mutex_unlock(&buffer->mutex);
        return NULL;
    }
    
    // ✅ 实现真正的"消费"逻辑：标记帧为已使用并更新缓冲区状态
    // 保存帧数据指针（因为后续可能修改缓冲区）
    FrameData* consumed_frame = latest_frame;
    
    #if 0
    // 标记为已消费（无效）
    latest_frame->valid = 0;
    buffer->count--;
    
    // 如果消费的是最老的帧（read_idx位置的帧），需要更新读指针
    if (latest_idx == buffer->read_idx) {
        // 移动到下一个位置
        buffer->read_idx = (buffer->read_idx + 1) % BUFFER_SIZE;
        
        // 跳过连续的无效帧，直到找到下一个有效帧或缓冲区为空
        while (buffer->count > 0) {
            FrameData* next_frame = &buffer->frames[buffer->read_idx];
            if (next_frame->valid) {
                break;  // 找到有效帧，停止
            }
            // 跳过无效帧
            buffer->read_idx = (buffer->read_idx + 1) % BUFFER_SIZE;
        }
    }
    #endif
    pthread_mutex_unlock(&buffer->mutex);
    
    // 返回已消费的帧指针（注意：此时帧的valid已被设置为0）
    return consumed_frame;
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
