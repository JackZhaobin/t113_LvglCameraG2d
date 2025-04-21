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
#include <zlog.h>
#include"App.h"

#define DISP_BUF_SIZE (128 * 1024)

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
		 dzlog_info("");
	}

	return NULL;
}

unsigned char argb_data[1024*600*4] = {0};
lv_color_t testBuf[1024 * 600] = {0};  // 用于存储转换后的数据
uint8_t *rgb_b = NULL;
void *RunLvglThrdFxn(void *arg)
{

	SysRunParamHandle  hSysRunParam = (SysRunParamHandle)arg;
	MbxVideoHandle     hMbxVideo    = hSysRunParam->hMbxVideo;
	G2dParamHandle     hG2dParam    = &hSysRunParam->mG2dParam;
	G2dCtrlHandle        hG2dCtrl   = hSysRunParam->hG2dCtrl;


	pthread_t	 		   tid;
	VideoFrameHandle   hVideoFrame;
	int                num, ret, cnt = 0, flag = 0;

	struct timespec    start, end; // 定义起始和结束时间
	double             elapsed_time;

	eCAP_DATA_TYPE     capDataType; 


	dzlog_info("");
	/*获取G2D 参数*/
	GetG2dConfigParam(hG2dParam);


	G2dCtrlInit(&hG2dCtrl->mG2dFeature[G2D_CTRL_USB_CAMERA], &hG2dParam->mG2dModeSetting[G2D_JSON_USB_CAMERA]);
	G2dCtrlInit(&hG2dCtrl->mG2dFeature[G2D_CTRL_DVP_CAMERA], &hG2dParam->mG2dModeSetting[G2D_JSON_DVP_CAMERA]);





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
    disp_drv.flush_cb   = fbdev_flush;
//    disp_drv.hor_res    = 800;
//    disp_drv.ver_res    = 480;
    disp_drv.hor_res    = 1024;
    disp_drv.ver_res    = 600;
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
    uint16_t  width = 1024, height = 600;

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

	dzlog_info("");


   // 3. 设置图像数据
   //lv_img_set_src(img, &img_dsc_true_color);

   // 4. 可选：设置图像位置
   lv_obj_align(img, LV_ALIGN_CENTER, 0, 0);

   dzlog_info("");
#endif

	dzlog_info("");
   	if (pthread_create(&tid, NULL, LvglTimerThrdFxn, NULL) < 0)
   	{
   		dzlog_error( "Failure to create thread");
   		return NULL;
   	}

	dzlog_info("");

   //	pthread_join(tid, NULL);

   
    while(1)
    {
		dzlog_info("");
    	ret = MBX_pend(hMbxVideo->mbx_src2dst, (void **)&hVideoFrame);
		if(ret == MBX_OK)
		{

			clock_gettime(CLOCK_MONOTONIC, &start);
			/*   */

			/*这个是USB的*/
			//memcpy(hG2dCtrl->mG2dFeature[G2D_CTRL_USB_CAMERA].src_ion.virt_addr, hVideoFrame->buf, hVideoFrame->u32DataLen);
			//G2dCtrlBlt(hG2dCtrl, G2D_CTRL_USB_CAMERA);


			/*这个是DVP的*/
			//memcpy(hG2dCtrl->mG2dFeature[G2D_CTRL_USB_CAMERA].src_ion.virt_addr, hVideoFrame->buf, hVideoFrame->u32DataLen);
			//G2dCtrlBlt(hG2dCtrl, G2D_CTRL_USB_CAMERA);


			
			capDataType = hVideoFrame->capDataType;

			dzlog_info("capDataType = %d, hVideoFrame->buf = %p, hVideoFrame->u32DataLen = %d", capDataType, hVideoFrame->buf, hVideoFrame->u32DataLen);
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
				//writeFile("g2d_1024_600_argb_20250330v01.bin", hG2dCtrl->mG2dFeature[capDataType].dst_ion.virt_addr, 1024*600*4);
			}
			dzlog_info("capDataType = %d", capDataType);
			dzlog_info("dst_ion.virt_addr = %p", hG2dCtrl->mG2dFeature[capDataType].dst_ion.virt_addr);


			if (hG2dCtrl && hG2dCtrl->mG2dFeature[capDataType].dst_ion.virt_addr)
			{
				img_dsc_raw.data = hG2dCtrl->mG2dFeature[capDataType].dst_ion.virt_addr;
				lv_obj_invalidate(img);

			}
			else
			{
				dzlog_error("Invalid pointer detected!");
			}

			

			//rgb_b = (uint8_t *)hG2dCtrl->dst_ion.virt_addr;

		//	clock_gettime(CLOCK_MONOTONIC, &start);
//			for(uint32_t i = 0; i < width * height; i++)
//			{
//				testBuf[i] = lv_color_make(*(rgb_b + 3*i), *(rgb_b+3*i+1), *(rgb_b+3*i+2));
//			}
//			clock_gettime(CLOCK_MONOTONIC, &end);
	//		elapsed_time = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
	//		dzlog_info("lv_color_make take times: %.9fs, cnt = %d", elapsed_time, cnt);

		

			now = time(NULL);
			tm_info = localtime(&now);
			dzlog_info("LVGL thread currentDate: %04d-%02d-%02d %02d:%02d:%02d\n",
								tm_info->tm_year + 1900, // 年份（从1900年开始计数）
								tm_info->tm_mon + 1,     // 月份（0-11，需要加1）
								tm_info->tm_mday,        // 日期
								tm_info->tm_hour,        // 小时
								tm_info->tm_min,         // 分钟
								tm_info->tm_sec);


			//lv_img_set_src(img, &img_dsc_true_color);
//			img_dsc.data = hG2dCtrl->dst_ion.virt_addr;
//			 // 创建图像对象
//			lv_obj_t *img = lv_img_create(lv_scr_act());
//			lv_img_set_src(img, &img_dsc);
//			lv_obj_center(img);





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
			usleep(1000000);
			dzlog_warn("Has no valid mailbox from mbx_dst2src, Empty, sleep...");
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


