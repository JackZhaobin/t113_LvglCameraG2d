/*
 * TianLvglThrd.c
 *
 *  Created on: 2024年12月22日
 *      Author: 86150
 */

//extern "C" {
	#include "lvgl/lvgl.h"
	#include "lv_demos/lv_demo.h"
	#include "lv_drivers/display/fbdev.h"
	#include "lv_drivers/indev/evdev.h"
//}

#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <sys/time.h>
#include <string.h>  /* 用于memset函数 */
#include <zlog.h>
#include"App.h"
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <sys/mman.h>

#define DISP_BUF_SIZE (128 * 1024)

/* 虚拟分辨率和物理分辨率定义 */
#define VIRTUAL_WIDTH  320
#define VIRTUAL_HEIGHT 240
#define PHYSICAL_WIDTH  1024
#define PHYSICAL_HEIGHT 600

#if 0
/*Set in lv_conf.h as `LV_TICK_CUSTOM_SYS_TIME_EXPR`*/
uint32_t custom_tick_get(void)
{
    static uint64_t start_ms = 0;
    if(start_ms == 0) {
        struct timeval tv_start;
        gettimeofday(&tv_start, NULL);
        start_ms = (tv_start.tv_sec * 1000000 + tv_start.tv_usec) / 1000;
    }

    struct timeval tv_now;
    gettimeofday(&tv_now, NULL);
    uint64_t now_ms;
    now_ms = (tv_now.tv_sec * 1000000 + tv_now.tv_usec) / 1000;

    uint32_t time_ms = now_ms - start_ms;
    return time_ms;
}
#endif
//int main(void)




void *LvglTimerThrdFxn(void* arg)
{

	while(1)
	{
		 lv_timer_handler();
		 usleep(5000);
		 //dzlog_info("");
	}

	return NULL;
}

/*
 * 自定义flush回调函数：将320x240的LVGL缓冲区居中显示在1024x600的物理屏上
 * 不进行缩放，1:1显示（周围会有黑边）
 */
static void custom_flush_cb(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)
{
    static int fb_fd = -1;
    static void *fb_mem = NULL;
    static struct fb_var_screeninfo vinfo;
    static struct fb_fix_screeninfo finfo;
    static int fb_initialized = 0;
    
    /* 初始化framebuffer（只初始化一次） */
    if (!fb_initialized) {
        fb_fd = open("/dev/fb0", O_RDWR);
        if (fb_fd < 0) {
            dzlog_error("Failed to open framebuffer device");
            lv_disp_flush_ready(disp_drv);
            return;
        }
        
        if (ioctl(fb_fd, FBIOGET_FSCREENINFO, &finfo) < 0) {
            dzlog_error("Failed to get framebuffer fixed info");
            close(fb_fd);
            lv_disp_flush_ready(disp_drv);
            return;
        }
        
        if (ioctl(fb_fd, FBIOGET_VSCREENINFO, &vinfo) < 0) {
            dzlog_error("Failed to get framebuffer variable info");
            close(fb_fd);
            lv_disp_flush_ready(disp_drv);
            return;
        }
        
        /* 映射framebuffer到内存 */
        long screensize = vinfo.xres * vinfo.yres * vinfo.bits_per_pixel / 8;
        fb_mem = mmap(NULL, screensize, PROT_READ | PROT_WRITE, MAP_SHARED, fb_fd, 0);
        if (fb_mem == MAP_FAILED) {
            dzlog_error("Failed to mmap framebuffer");
            close(fb_fd);
            lv_disp_flush_ready(disp_drv);
            return;
        }
        
        fb_initialized = 1;
        dzlog_info("Framebuffer initialized: %dx%d, %d bpp", vinfo.xres, vinfo.yres, vinfo.bits_per_pixel);
    }
    
    if (fb_mem == NULL) {
        lv_disp_flush_ready(disp_drv);
        return;
    }
    
    /* 计算在物理屏上的起始位置（居中显示，不缩放） */
    int offset_x = (PHYSICAL_WIDTH - VIRTUAL_WIDTH) / 2;   /* (1024 - 320) / 2 = 352 */
    int offset_y = (PHYSICAL_HEIGHT - VIRTUAL_HEIGHT) / 2; /* (600 - 240) / 2 = 180 */
    
    /* 获取LVGL缓冲区的区域信息 */
    int32_t x1 = area->x1;
    int32_t y1 = area->y1;
    int32_t x2 = area->x2;
    int32_t y2 = area->y2;
    int32_t w = x2 - x1 + 1;
    int32_t h = y2 - y1 + 1;
    
    /* 计算每像素字节数（假设32位，BGRA格式） */
    int bytes_per_pixel = vinfo.bits_per_pixel / 8;
    if (bytes_per_pixel != 4) {
        dzlog_warn("Framebuffer is not 32bpp, may not work correctly");
    }
    
    /* 计算目标区域在物理屏上的范围（1:1映射，不缩放） */
    int32_t dst_x1 = offset_x + x1;
    int32_t dst_y1 = offset_y + y1;
    int32_t dst_x2 = offset_x + x2;
    int32_t dst_y2 = offset_y + y2;
    
    /* 边界检查：确保目标区域在物理屏范围内 */
    if (dst_x1 < 0 || dst_y1 < 0 || dst_x2 >= PHYSICAL_WIDTH || dst_y2 >= PHYSICAL_HEIGHT) {
        /* 如果超出范围，只处理在范围内的部分 */
        if (dst_x1 < 0) dst_x1 = 0;
        if (dst_y1 < 0) dst_y1 = 0;
        if (dst_x2 >= PHYSICAL_WIDTH) dst_x2 = PHYSICAL_WIDTH - 1;
        if (dst_y2 >= PHYSICAL_HEIGHT) dst_y2 = PHYSICAL_HEIGHT - 1;
    }
    
    /* 将LVGL的lv_color_t转换为BGRA并直接映射到物理屏（1:1，不缩放） */
    for (int32_t py = 0; py < h; py++) {
        for (int32_t px = 0; px < w; px++) {
            /* 计算在物理屏上的目标位置 */
            int32_t dst_x = offset_x + x1 + px;
            int32_t dst_y = offset_y + y1 + py;
            
            /* 边界检查：确保目标位置在物理屏范围内 */
            if (dst_x < 0 || dst_x >= PHYSICAL_WIDTH || dst_y < 0 || dst_y >= PHYSICAL_HEIGHT) {
                continue;
            }
            
            /* 计算在LVGL缓冲区中的索引 */
            int32_t src_idx = py * w + px;
            
            /* 获取LVGL颜色 */
            lv_color_t color = color_p[src_idx];
            
            /* 转换为BGRA格式（LVGL通常使用RGB565或RGB888） */
            uint8_t r = LV_COLOR_GET_R(color);
            uint8_t g = LV_COLOR_GET_G(color);
            uint8_t b = LV_COLOR_GET_B(color);
            uint8_t a = 255; /* 假设完全不透明 */
            
            /* 计算framebuffer中的像素位置 */
            int32_t fb_offset = (dst_y * PHYSICAL_WIDTH + dst_x) * bytes_per_pixel;
            uint8_t *fb_pixel = (uint8_t *)fb_mem + fb_offset;
            
            /* 写入BGRA数据到framebuffer */
            fb_pixel[0] = b;  /* Blue */
            fb_pixel[1] = g;  /* Green */
            fb_pixel[2] = r;  /* Red */
            fb_pixel[3] = a;  /* Alpha */
        }
    }
    
    /* 通知LVGL刷新完成 */
    lv_disp_flush_ready(disp_drv);
}

/*
 * 生成本地BGRA图像数据（LVGL的LV_IMG_CF_TRUE_COLOR_ALPHA格式）
 * @param argb_data: BGRA数据缓冲区（格式：B G R A，每个像素4字节）
 * @param width: 图像宽度
 * @param height: 图像高度
 * @param frame_count: 当前帧计数，用于生成动画效果
 * 
 * 注意：LVGL的LV_IMG_CF_TRUE_COLOR_ALPHA格式字节顺序为：B G R A (BGRA)
 */
static void generate_local_argb_image(uint8_t *argb_data, uint16_t width, uint16_t height, uint32_t frame_count)
{
	int i, j;
	uint32_t pixel_index;
	uint8_t r, g, b, a;
	
	/* 生成动态BGRA图像 */
	for (j = 0; j < height; j++) {
		for (i = 0; i < width; i++) {
			pixel_index = (j * width + i) * 4;
			
			/* 在左上角绘制帧号标识区域（200x100像素） */
			if (i < 200 && j < 100) {
				/* 背景色：根据帧号变化，每帧不同（使用不同质数确保颜色变化明显） */
				uint8_t bg_r = (frame_count * 37) % 256;
				uint8_t bg_g = (frame_count * 73) % 256;
				uint8_t bg_b = (frame_count * 101) % 256;
				
				/* 在中心区域（20-180, 20-80）绘制帧号的条形码式显示 */
				/* 将帧号分成多个条带，每个条带代表帧号的某个位范围 */
				if (i >= 20 && i < 180 && j >= 20 && j < 80) {
					/* 将160像素宽度分成32个条带，每个条带5像素宽，代表32位帧号的一个位 */
					int bar_index = (i - 20) / 5;
					if (bar_index < 32) {
						uint32_t frame_bits = frame_count;
						int bit_value = (frame_bits >> (31 - bar_index)) & 1;
						
						/* 根据位值显示不同颜色 */
						if (bit_value) {
							r = 255; g = 255; b = 255;  /* 白色表示1 */
						} else {
							r = 0; g = 0; b = 0;        /* 黑色表示0 */
						}
					} else {
						/* 超出范围，使用背景色 */
						r = bg_r; g = bg_g; b = bg_b;
					}
				} else {
					/* 边框区域，使用动态变化的背景色 */
					r = bg_r; g = bg_g; b = bg_b;
				}
				
				a = 255;
			} else {
				/* 主画面区域：彩色渐变 + 移动效果 */
				/* 根据像素位置和帧计数生成颜色 */
				r = ((i + frame_count) % 256);                    /* 红色分量：横向渐变，随时间移动 */
				g = ((j + frame_count * 2) % 256);              /* 绿色分量：纵向渐变，随时间移动 */
				b = ((i + j + frame_count * 3) % 256);          /* 蓝色分量：对角线渐变 */
				a = 255;                                         /* Alpha通道：完全不透明 */
			}
			
			/* 写入BGRA数据（LVGL格式：B G R A） */
			argb_data[pixel_index]     = b;  /* Blue */
			argb_data[pixel_index + 1] = g;  /* Green */
			argb_data[pixel_index + 2] = r;  /* Red */
			argb_data[pixel_index + 3] = a;  /* Alpha */
		}
	}
}

/* 使用虚拟分辨率大小 */
unsigned char argb_data[VIRTUAL_WIDTH * VIRTUAL_HEIGHT * 4] = {0};
lv_color_t testBuf[VIRTUAL_WIDTH * VIRTUAL_HEIGHT] = {0};  // 用于存储转换后的数据
uint8_t *rgb_b = NULL;
void *RunLvglThrdFxn(void *arg)
{

	SysRunParamHandle  hSysRunParam = (SysRunParamHandle)arg;
	MbxVideoHandle     hMbxVideo    = hSysRunParam->hMbxVideo;
	//G2dParamHandle     hG2dParam    = &hSysRunParam->mG2dParam;
	//G2dCtrlHandle        hG2dCtrl   = hSysRunParam->hG2dCtrl;
//add new
	G2dParamHandle     hG2dParam    = &hSysRunParam->mG2dParam;
	G2dCtrlHandle      hG2dCtrl     = hSysRunParam->hG2dCtrl;



	pthread_t	 		   tid;
	VideoFrameHandle   hVideoFrame;
	int                num, ret, cnt = 0, flag = 0;

	struct timespec    start, end; // 定义起始和结束时间
	double             elapsed_time;

	eCAP_DATA_TYPE     capDataType; 

	struct timeval     tv;
	long long timestamp_now, timestamp_save;
	int np = 0;
	char fileName[128] = {0};


	dzlog_info("");

	
	/*获取G2D 参数*/
	//GetG2dConfigParam(hG2dParam);
	//G2dCtrlInit(&hG2dCtrl->mG2dFeature[G2D_CTRL_USB_CAMERA], &hG2dParam->mG2dModeSetting[G2D_JSON_USB_CAMERA]);
	//G2dCtrlInit(&hG2dCtrl->mG2dFeature[G2D_CTRL_DVP_CAMERA], &hG2dParam->mG2dModeSetting[G2D_JSON_DVP_CAMERA]);





    /*LittlevGL init*/
    lv_init();

    /*Linux frame buffer device init*/
    fbdev_init();

    /*A small buffer for LittlevGL to draw the screen's content*/
    static lv_color_t buf[DISP_BUF_SIZE];

    /*Initialize a descriptor for the buffer*/
    static lv_disp_draw_buf_t disp_buf;
    lv_disp_draw_buf_init(&disp_buf, buf, NULL, DISP_BUF_SIZE);

    /*Initialize and register a display driver*/
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.draw_buf   = &disp_buf;
    /* 使用自定义flush回调函数实现320x240到1024x600的缩放 */
    disp_drv.flush_cb   = custom_flush_cb;
    /* 设置LVGL虚拟分辨率为320x240 */
    disp_drv.hor_res    = VIRTUAL_WIDTH;   /* 320 */
    disp_drv.ver_res    = VIRTUAL_HEIGHT;  /* 240 */
    lv_disp_drv_register(&disp_drv);

    evdev_init();
    static lv_indev_drv_t indev_drv_1;
    lv_indev_drv_init(&indev_drv_1); /*Basic initialization*/
    indev_drv_1.type = LV_INDEV_TYPE_POINTER;

    /*This function will be called periodically (by the library) to get the mouse position and state*/
    indev_drv_1.read_cb = evdev_read;
    lv_indev_t *mouse_indev = lv_indev_drv_register(&indev_drv_1);


    /*Set a cursor for the mouse*/
    // LV_IMG_DECLARE(mouse_cursor_icon)
    // lv_obj_t * cursor_obj = lv_img_create(lv_scr_act()); /*Create an image object for the cursor */
    // lv_img_set_src(cursor_obj, &mouse_cursor_icon);           /*Set the image source*/
    // lv_indev_set_cursor(mouse_indev, cursor_obj);             /*Connect the image  object to the driver*/


    /*Create a Demo*/
    //lv_demo_widgets();




//    //
//
    /* 使用虚拟分辨率作为图像尺寸 */
    uint16_t  width = VIRTUAL_WIDTH;   /* 320 */
    uint16_t  height = VIRTUAL_HEIGHT; /* 240 */

    time_t now ;
    struct tm *tm_info;


#define HZHY_USR_ADD
#ifdef HZHY_USR_ADD
 //转换RGB888到LVGL颜色格式
   for(int i = 0; i < width * height; i++) {
	   uint8_t r = 0;
	   uint8_t g = 0;
	   uint8_t b = 255;

	   argb_data[i*4] = 0;
	   argb_data[i*4 + 1] = 255;
	   argb_data[i*4 + 2] = 0;
	   argb_data[i*4 + 3] = 255;

	  // testBuf[i] = lv_color_make(r, g, b);
   }
//
//
//   lv_img_dsc_t img_dsc_true_color;
//
//
//   img_dsc_true_color.header.cf = LV_IMG_CF_TRUE_COLOR;
//   img_dsc_true_color.header.always_zero = 0;
//   img_dsc_true_color.header.reserved = 0;
//   img_dsc_true_color.header.w = width;
//   img_dsc_true_color.header.h = height;
//   img_dsc_true_color.data_size = width * height * sizeof(lv_color_t);
//   img_dsc_true_color.data = (uint8_t *)testBuf;
//
//
	dzlog_info("");
#if 1

   lv_obj_t * img = lv_img_create(lv_scr_act());
   lv_img_dsc_t img_dsc_raw;

  // img_dsc_raw.header.cf = LV_IMG_CF_RAW;
   img_dsc_raw.header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA;
   img_dsc_raw.header.always_zero = 0;
   img_dsc_raw.header.reserved = 0;
   img_dsc_raw.header.w = width;
   img_dsc_raw.header.h = height;
   img_dsc_raw.data_size = width * height * 4;
   img_dsc_raw.data = (uint8_t *)argb_data;

   lv_img_set_src(img, &img_dsc_raw);
#endif

	


   // 3. 设置图像数据
   //lv_img_set_src(img, &img_dsc_true_color);

   // 4. 可选：设置图像位置
   lv_obj_align(img, LV_ALIGN_CENTER, 0, 0);

  
#endif

	
   	if (pthread_create(&tid, NULL, LvglTimerThrdFxn, NULL) < 0)
   	{
   		dzlog_error( "Failure to create thread");
   		return NULL;
   	}

	

   //	pthread_join(tid, NULL);
   
   /* 
    * 主循环：每40ms刷新LVGL显示
    * 使用本地生成的ARGB图像数据，每帧更新画面内容
    * 这样可以在固定频率下循环显示不同画面，方便使用G2D的物理地址进行转换
    */
   static uint32_t frame_count = 0;  /* 帧计数器，用于生成动态画面 */

   

   //struct timeval     tv;
   static long long timestamp_before, timestamp_after;
   sleep(5);
   generate_local_argb_image(argb_data, width, height, frame_count);
#if 0
   while(1)
   {
		/* 更新LVGL时钟，告知LVGL已经过去40ms */
	//	lv_tick_inc(40);
		
		/* 生成新的ARGB图像数据 */
		/* 测试generate_local_argb_image耗时 */
		long long gen_start, gen_end;
		gettimeofday(&tv, NULL);
		gen_start = secs_to_msecs(tv.tv_sec, tv.tv_usec);
		generate_local_argb_image(argb_data, width, height, frame_count);
		gettimeofday(&tv, NULL);
		gen_end = secs_to_msecs(tv.tv_sec, tv.tv_usec);
		
		/* 每10帧输出一次耗时信息，避免输出过多 */
		if(frame_count % 10 == 0)
		{
			printf("[Generate Image] size=%dx%d, elapsed=%lld ms (%.3f ms), frame_count=%d\n", 
			       width, height, gen_end - gen_start, 
			       (gen_end - gen_start) / 1000.0, frame_count);
		}
		
		frame_count++;  /* 增加帧计数，用于生成动画效果 */
		
		/* 更新图像数据指针（实际上已经指向argb_data，这里确保数据已更新） */
		/* img_dsc_raw.data 已经在初始化时指向 argb_data，无需再次赋值 */
		/* 标记图像需要刷新 */
		lv_obj_invalidate(img);
		




	//	G2dCtrlBlt(hG2dCtrl, G2D_CTRL_G2D_TCON);

		// if(frame_count % 100 == 0)
		if(frame_count % 2 == 0)
		{
			gettimeofday(&tv, NULL);
			timestamp_before = secs_to_msecs(tv.tv_sec, tv.tv_usec);
			//writeFile("argb_320_240_1109v02.bin", argb_data, width * height * 4);
			gettimeofday(&tv, NULL);
			timestamp_after = secs_to_msecs(tv.tv_sec, tv.tv_usec);
			printf("writeFile take times: %lld ms, frame_count = %d\n", timestamp_after - timestamp_before, frame_count);
		}

//		gettimeofday(&tv, NULL);
  //  	timestamp_before = secs_to_msecs(tv.tv_sec, tv.tv_usec);

		//printf("G2D_CTRL_G2D_TCON  writeFile:  before= %lld ms, after = %lld ms, eclaps time = %d ms\n",  timestamp_after, timestamp_before, timestamp_before - timestamp_after  );



		/* 处理LVGL的任务和刷新显示 */
		//lv_timer_handler();
		/* 休眠40ms，控制刷新频率为25fps (1000ms/40ms = 25fps) */
		 usleep(40000);
		//usleep(1000000);
   }
#endif
   
    while(1)
    {

	    gettimeofday(&tv, NULL);
		timestamp_now = secs_to_msecs(tv.tv_sec, tv.tv_usec);
		printf("LvglTimerThrdFxn: the interval of two frames is %lld ms, np = %d\n", timestamp_now - timestamp_save, np++);
		timestamp_save = timestamp_now;

		
    	ret = MBX_pend(hMbxVideo->mbx_src2dst, (void **)&hVideoFrame);
		if(ret == MBX_OK)
		{

		
			
#if 0
			capDataType = hVideoFrame->capDataType;
			printf("GET :capDataType = %d, hVideoFrame->buf = %p, hVideoFrame->u32DataLen = %d, cnt = %d\n", capDataType, hVideoFrame->buf, hVideoFrame->u32DataLen, cnt++);
			memcpy(hG2dCtrl->mG2dFeature[capDataType].src_ion.virt_addr, hVideoFrame->buf, hVideoFrame->u32DataLen);
			if(np == 100)
			{
				//writeFile("yuv422_usb0_256_784.bin", hVideoFrame->buf,  hVideoFrame->u32DataLen);
			}

			
			G2dCtrlBlt(hG2dCtrl, (eG2D_CTRL_CAMERA_TYPE)capDataType);

			if(np == 100)
			{
				//writeFile("argb_usb0_1024_600.bin", img_dsc_raw.data,  img_dsc_raw.data_size);
			}





			if (hG2dCtrl && hG2dCtrl->mG2dFeature[capDataType].dst_ion.virt_addr)
			{
				img_dsc_raw.data = hG2dCtrl->mG2dFeature[capDataType].dst_ion.virt_addr;
				lv_obj_invalidate(img);

			}
			else
			{
				printf("Invalid pointer detected!");
			}

#endif		


			
			//pthread_mutex_lock(&hSysRunParam->lock_tcon);
			img_dsc_raw.data = hVideoFrame->buf;
			lv_obj_invalidate(img);
			//pthread_mutex_lock(&hSysRunParam->lock_tcon);



			/*  */

			/*释放资源*/
			ret = MBX_post(hMbxVideo->mbx_dst2src, hVideoFrame, 0);
			if(ret != MBX_OK)
			{
				printf("Has no valid mailbox to mbx_src2dst, Full");
			}
		}
		else
		{
			usleep(1000000);
			printf("Has no valid mailbox from mbx_dst2src, Empty, sleep...");
		}

    }

   	pthread_join(tid, NULL);


    /*Handle LitlevGL tasks (tickless mode)*/
    while(1) {
        lv_timer_handler();
        usleep(5000);
    }

    return NULL;
}


