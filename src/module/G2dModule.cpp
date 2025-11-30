/*
 * G2dModule.c
 *
 *  Created on: 2024年12月27日
 *      Author: 86150
 */

#include "G2dModule.h"
#include <linux/fb.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <string.h>
#include <errno.h>

int fd = 0;


G2dCtrlHandle ghG2dCtrl = NULL;


/*
 *
 */
G2dCtrlHandle G2dCtrlCreate()
{
	G2dCtrlHandle hG2dCtrl = NULL;


	hG2dCtrl = (G2dCtrlHandle)malloc(sizeof(G2dCtrlObj));
	if(hG2dCtrl == NULL)
	{
		dzlog_error("Malloc hG2dCtrl Failed!");
	}
	memset(hG2dCtrl, 0, sizeof(G2dCtrlObj));


	hG2dCtrl->g2d_fd  =  open("/dev/g2d", O_RDWR);
	if(hG2dCtrl->g2d_fd  <= 0)
	{
		dzlog_error("open /dev/g2d failed!");
		return NULL;
	}



	ghG2dCtrl = hG2dCtrl;

	return hG2dCtrl;
}

/*
 *
 */
void G2dCtrlDestroy(G2dCtrlHandle hG2dCtrl)
{
	SAFT_FREE(hG2dCtrl);
}



int ion_open(void)
{
	int fd = open("/dev/ion", O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		printf("open ion device failed!%s\n", strerror(errno));
	printf("[%s]: success fd = %d\n", __func__, fd);
	return fd;
}



/*
 *
 */
static int is_iommu_enabled(void)
{
	struct stat iommu_sysfs;
	if (stat("/sys/class/iommu", &iommu_sysfs) == 0 &&
	    S_ISDIR(iommu_sysfs.st_mode))
		return 1;
	else
		return 0;
}


/*
 *
 */
int ion_memory_request(struct ion_info *ion, int mem_size)
{
	struct ion_allocation_data data;
	int ret = -1;
	int ion_fd;

	if(ghG2dCtrl->ion_fd <= 0)
	{
		ghG2dCtrl->ion_fd = ion_open();
		if (ghG2dCtrl->ion_fd < 0)
		{

			dzlog_error("Error to ion_open!");
			return -1;
		}
	}
	ion_fd = ghG2dCtrl->ion_fd;


	printf("%s(%d): ion_fd %d\n", __func__, __LINE__, ion_fd);

	/* alloc buffer */
	if (is_iommu_enabled())
		data.heap_id_mask = ION_SYSTEM_HEAP_MASK;
	else
		data.heap_id_mask = ION_DMA_HEAP_MASK;

	data.len = mem_size;
	data.flags = ION_FLAG_CACHED;

	printf("%s(%d): ION_HEAP_TYPE 0x%x\n", __func__, __LINE__, data.heap_id_mask);

	ret = ioctl(ion_fd, ION_IOC_ALLOC, &data);
	if(ret < 0) {
		printf("%s(%d): ION_IOC_ALLOC err, ret = %d\n", __func__, __LINE__, ret);
		data.fd = -1;
		goto out;
	}
	printf("%s(%d): ION_IOC_ALLOC succes, dmabuf-fd = %d, size = %d\n",
				__func__, __LINE__, ret, data.len);
	printf("\n");

	ion->virt_addr = mmap(NULL, mem_size, PROT_READ|PROT_WRITE, MAP_SHARED, data.fd, 0);

	if (ion->virt_addr == MAP_FAILED) {
		printf("%s(%d): mmap err, ret %p\n", __func__, __LINE__, ion->virt_addr);
		data.fd = -1;
	}

	ion->alloc_data = data;
out:
	return data.fd;
}


void ion_memory_release(int fd)
{
	close(fd);

	return;
}

/*
 * g2d_lbc_rot -flag 0  -lbc 0 -in_fb 38 800 480 -src_rect 0 0 800 480 -out_fb 8 800 480 -dst_rect 0 0 800 480 -src_file /tmp/en_src_800x480_yuv422_01.bin -dst_file /tmp/en_src_800x480_rgb888_022.bin
 */
int G2dCtrlInit(G2dFeatureHandle hG2dFeature, G2dModeSettingHandle hG2dModeSetting)
{
	int          ret    = 0;
	uint32_t 	 in_size, out_size;
	int          src_fd = 0, dst_fd = 0;


	hG2dFeature->is_lbc = hG2dModeSetting->is_lbc;

	hG2dFeature->info.blt.flag_h = hG2dModeSetting->flag_h;

	hG2dFeature->info.blt.src_image_h.format      = hG2dModeSetting->src_image_h_format;
	hG2dFeature->info.blt.src_image_h.width       = hG2dModeSetting->src_image_h_width;
	hG2dFeature->info.blt.src_image_h.height      = hG2dModeSetting->src_image_h_height;
	hG2dFeature->info.blt.src_image_h.clip_rect.x = hG2dModeSetting->src_image_h_clip_rect_x;
	hG2dFeature->info.blt.src_image_h.clip_rect.y = hG2dModeSetting->src_image_h_clip_rect_y;
	hG2dFeature->info.blt.src_image_h.clip_rect.w = hG2dModeSetting->src_image_h_clip_rect_w;
	hG2dFeature->info.blt.src_image_h.clip_rect.h = hG2dModeSetting->src_image_h_clip_rect_h;

	hG2dFeature->info.blt.dst_image_h.format      = hG2dModeSetting->dst_image_h_format;
	hG2dFeature->info.blt.dst_image_h.width       = hG2dModeSetting->dst_image_h_width;
	hG2dFeature->info.blt.dst_image_h.height      = hG2dModeSetting->dst_image_h_height;
	hG2dFeature->info.blt.dst_image_h.clip_rect.x = hG2dModeSetting->dst_image_h_clip_rect_x;
	hG2dFeature->info.blt.dst_image_h.clip_rect.y = hG2dModeSetting->dst_image_h_clip_rect_y;
	hG2dFeature->info.blt.dst_image_h.clip_rect.w = hG2dModeSetting->dst_image_h_clip_rect_w;
	hG2dFeature->info.blt.dst_image_h.clip_rect.h = hG2dModeSetting->dst_image_h_clip_rect_h;


	in_size  = hG2dFeature->info.blt.src_image_h.width * hG2dFeature->info.blt.src_image_h.height * 2;
	//out_size = hG2dCtrl->info.blt.dst_image_h.width * hG2dCtrl->info.blt.dst_image_h.height * 3;
	out_size = hG2dFeature->info.blt.dst_image_h.width * hG2dFeature->info.blt.dst_image_h.height * 4;

	src_fd = ion_memory_request(&hG2dFeature->src_ion, in_size);
	dst_fd = ion_memory_request(&hG2dFeature->dst_ion, out_size);

	dzlog_info("src_fd = %d, dst_fd = %d", src_fd, dst_fd);

	hG2dFeature->info.blt.src_image_h.fd = src_fd;
	hG2dFeature->info.blt.dst_image_h.fd = dst_fd;

	hG2dFeature->in_size  = in_size;
	hG2dFeature->out_size = out_size;

	hG2dFeature->usedFlag = true;





	return ret;
}


int G2dBltInit(G2dBldHandle hG2dBld, G2dBldSettingHandle hG2dBldSetting)
{
	int          ret    = 0;

	uint32_t	 out_size;
	int          dst_fd = 0;
	

	hG2dBld->info.src_image[0].fd = 0;// 需初始化
	hG2dBld->info.src_image[1].fd = 0;// 需初始化
	hG2dBld->info.dst_image.fd = 0;// 需初始化

	/*default setting*/
	hG2dBld->info.src_image[0].align[0] = 0;
	hG2dBld->info.src_image[0].align[1] = hG2dBld->info.src_image[0].align[0];
	hG2dBld->info.src_image[0].align[2] = hG2dBld->info.src_image[0].align[0];
	hG2dBld->info.src_image[1].align[0] = 0;
	hG2dBld->info.src_image[1].align[1] = hG2dBld->info.src_image[1].align[0];
	hG2dBld->info.src_image[1].align[2] = hG2dBld->info.src_image[1].align[0];
	hG2dBld->info.dst_image.align[0] = hG2dBld->info.src_image[0].align[0];
	hG2dBld->info.dst_image.align[1] = hG2dBld->info.src_image[0].align[0];
	hG2dBld->info.dst_image.align[2] = hG2dBld->info.src_image[0].align[0];

	hG2dBld->info.src_image[0].mode = G2D_GLOBAL_ALPHA;
	hG2dBld->info.src_image[1].mode = G2D_GLOBAL_ALPHA;
	hG2dBld->info.dst_image.mode = G2D_GLOBAL_ALPHA;


	/*json param setting*/
	hG2dBld->info.src_image[0].alpha = hG2dBldSetting->src_image_0_alpha;
	hG2dBld->info.src_image[1].alpha = 0xff - hG2dBld->info.src_image[0].alpha;
	hG2dBld->info.dst_image.alpha = 0xff;


	hG2dBld->info.src_image[0].format = hG2dBldSetting->src_image_0_format;
	hG2dBld->info.src_image[0].width  = hG2dBldSetting->src_image_0_width;
	hG2dBld->info.src_image[0].height = hG2dBldSetting->src_image_0_height;
	hG2dBld->info.src_image[0].clip_rect.x = hG2dBldSetting->src_image_0_clip_rect_x;
	hG2dBld->info.src_image[0].clip_rect.y = hG2dBldSetting->src_image_0_clip_rect_y;
	hG2dBld->info.src_image[0].clip_rect.w = hG2dBldSetting->src_image_0_clip_rect_w;
	hG2dBld->info.src_image[0].clip_rect.h = hG2dBldSetting->src_image_0_clip_rect_h;
	hG2dBld->info.src_image[0].coor.x = hG2dBldSetting->src_image_0_coor_x;
	hG2dBld->info.src_image[0].coor.y = hG2dBldSetting->src_image_0_coor_y;


	hG2dBld->info.src_image[1].format = hG2dBldSetting->src_image_1_format;
	hG2dBld->info.src_image[1].width  = hG2dBldSetting->src_image_1_width;
	hG2dBld->info.src_image[1].height = hG2dBldSetting->src_image_1_height;
	hG2dBld->info.src_image[1].clip_rect.x = hG2dBldSetting->src_image_1_clip_rect_x;
	hG2dBld->info.src_image[1].clip_rect.y = hG2dBldSetting->src_image_1_clip_rect_y;
	hG2dBld->info.src_image[1].clip_rect.w = hG2dBldSetting->src_image_1_clip_rect_w;
	hG2dBld->info.src_image[1].clip_rect.h = hG2dBldSetting->src_image_1_clip_rect_h;
	hG2dBld->info.src_image[1].coor.x = hG2dBldSetting->src_image_1_coor_x;
	hG2dBld->info.src_image[1].coor.y = hG2dBldSetting->src_image_1_coor_y;

	hG2dBld->info.dst_image.format = hG2dBldSetting->dst_image_format;
	hG2dBld->info.dst_image.width  = hG2dBldSetting->dst_image_width;
	hG2dBld->info.dst_image.height = hG2dBldSetting->dst_image_height;
	hG2dBld->info.dst_image.clip_rect.x = hG2dBldSetting->dst_image_clip_rect_x;
	hG2dBld->info.dst_image.clip_rect.y = hG2dBldSetting->dst_image_clip_rect_y;
	hG2dBld->info.dst_image.clip_rect.w = hG2dBldSetting->dst_image_clip_rect_w;
	hG2dBld->info.dst_image.clip_rect.h = hG2dBldSetting->dst_image_clip_rect_h;

	
	out_size = hG2dBld->info.dst_image.width * hG2dBld->info.dst_image.height * 4;
	dst_fd = ion_memory_request(&hG2dBld->dst_ion, out_size);

	dzlog_info("G2d_bld: dst_fd = %d", dst_fd);

	
	hG2dBld->info.dst_image.fd = dst_fd;
	hG2dBld->out_size = out_size;

	

	return ret;	

}


/*
 * 获取 framebuffer 的物理地址
 */
static uint32_t get_fb_physical_address(const char *fb_device)
{
	int fb_fd;
	struct fb_fix_screeninfo finfo;
	uint32_t phy_addr = 0;

	fb_fd = open(fb_device, O_RDONLY);
	if (fb_fd < 0) {
		dzlog_error("Failed to open %s: %s", fb_device, strerror(errno));
		return 0;
	}

	if (ioctl(fb_fd, FBIOGET_FSCREENINFO, &finfo) < 0) {
		dzlog_error("Failed to get FBIOGET_FSCREENINFO: %s", strerror(errno));
		close(fb_fd);
		return 0;
	}

	phy_addr = (uint32_t)finfo.smem_start;
	close(fb_fd);

	dzlog_info("FB physical address from %s: 0x%08x", fb_device, phy_addr);
	return phy_addr;
}

/*
 * src 不使用fd 使用 phy_add.  ARGB --> YUV422SP   1024*600 --> 640*480  
 * 注:TCON 需要 将src 使用物理地址赋值
 */
int G2dTconInit(G2dFeatureHandle hG2dFeature, G2dModeSettingHandle hG2dModeSetting)
{
	int 		 ret	= 0;
	uint32_t	 in_size, out_size;
	int 		 src_fd = 0, dst_fd = 0;
	uint32_t     src_phy_addr = 0;

	/*获取 Fb0 BGRA 物理地址*/
	src_phy_addr = get_fb_physical_address("/dev/fb0");
	if (src_phy_addr == 0) {
		dzlog_warn("Failed to get fb0 physical address, using 0 (may not work correctly)");
	}

	hG2dFeature->info.blt.src_image_h.laddr[0] = src_phy_addr;
	hG2dFeature->info.blt.src_image_h.haddr[0] = 0;  /* T113S 是32位地址，高32位为0 */
	hG2dFeature->info.blt.src_image_h.use_phy_addr = 1;

	hG2dFeature->is_lbc = hG2dModeSetting->is_lbc;

	hG2dFeature->info.blt.flag_h = hG2dModeSetting->flag_h;

	hG2dFeature->info.blt.src_image_h.format	  = hG2dModeSetting->src_image_h_format;
	hG2dFeature->info.blt.src_image_h.width 	  = hG2dModeSetting->src_image_h_width;
	hG2dFeature->info.blt.src_image_h.height	  = hG2dModeSetting->src_image_h_height;
	hG2dFeature->info.blt.src_image_h.clip_rect.x = hG2dModeSetting->src_image_h_clip_rect_x;
	hG2dFeature->info.blt.src_image_h.clip_rect.y = hG2dModeSetting->src_image_h_clip_rect_y;
	hG2dFeature->info.blt.src_image_h.clip_rect.w = hG2dModeSetting->src_image_h_clip_rect_w;
	hG2dFeature->info.blt.src_image_h.clip_rect.h = hG2dModeSetting->src_image_h_clip_rect_h;

	hG2dFeature->info.blt.dst_image_h.format	  = hG2dModeSetting->dst_image_h_format;
	hG2dFeature->info.blt.dst_image_h.width 	  = hG2dModeSetting->dst_image_h_width;
	hG2dFeature->info.blt.dst_image_h.height	  = hG2dModeSetting->dst_image_h_height;
	hG2dFeature->info.blt.dst_image_h.clip_rect.x = hG2dModeSetting->dst_image_h_clip_rect_x;
	hG2dFeature->info.blt.dst_image_h.clip_rect.y = hG2dModeSetting->dst_image_h_clip_rect_y;
	hG2dFeature->info.blt.dst_image_h.clip_rect.w = hG2dModeSetting->dst_image_h_clip_rect_w;
	hG2dFeature->info.blt.dst_image_h.clip_rect.h = hG2dModeSetting->dst_image_h_clip_rect_h;


	in_size  = hG2dFeature->info.blt.src_image_h.width * hG2dFeature->info.blt.src_image_h.height * 4;
	out_size = hG2dFeature->info.blt.dst_image_h.width * hG2dFeature->info.blt.dst_image_h.height * 2;

	/*使用分配的ddr 即需要将源拷贝到这里*/
	//src_fd = ion_memory_request(&hG2dFeature->src_ion, in_size);
	
	dst_fd = ion_memory_request(&hG2dFeature->dst_ion, out_size);

	dzlog_info("src_fd = %d, dst_fd = %d", src_fd, dst_fd);

	hG2dFeature->info.blt.src_image_h.fd = src_fd;
	hG2dFeature->info.blt.dst_image_h.fd = dst_fd;

	hG2dFeature->in_size  = in_size;
	hG2dFeature->out_size = out_size;

	hG2dFeature->usedFlag = true;

	return ret;


}




int G2dFeatureDeinit(G2dFeatureHandle hG2dFeature)
{
	munmap(hG2dFeature->dst_ion.virt_addr, hG2dFeature->out_size);
	munmap(hG2dFeature->src_ion.virt_addr, hG2dFeature->in_size);

	ion_memory_release(hG2dFeature->info.blt.src_image_h.fd);
	ion_memory_release(hG2dFeature->info.blt.dst_image_h.fd);

	return 0;

}


int G2dBldDeinit(G2dBldHandle hG2dBld)
{
	
	munmap( hG2dBld->dst_ion.virt_addr, hG2dBld->out_size);

	ion_memory_release(hG2dBld->info.dst_image.fd);
	
	return 0;

}



/*
 *
 */
int G2dCtrlDeinit(G2dCtrlHandle hG2dCtrl)
{
	close(hG2dCtrl->ion_fd);
	close(hG2dCtrl->g2d_fd);
	return 0;
}


/*
 * 填充hG2dCtrl->src_ion.virt_addr
 */


/*
 *
 */
int G2dCtrlBlt(G2dCtrlHandle hG2dCtrl, eG2D_CTRL_CAMERA_TYPE  g2d_camera_type)
{
	int ret = 0;
	G2dFeatureHandle hG2dFeature;


	if(hG2dCtrl == NULL)
	{
		dzlog_error("hG2dCtrl is NULL");
		return -1;
	}
	hG2dFeature = &hG2dCtrl->mG2dFeature[g2d_camera_type];

	if((g2d_camera_type == G2D_CTRL_USB_CAMERA)||(g2d_camera_type == G2D_CTRL_DVP_CAMERA))
	{
		/*YUV-->ARGB*/
		ret = ioctl(hG2dCtrl->g2d_fd , G2D_CMD_BITBLT_H ,(unsigned long)(&hG2dFeature->info.blt));
	}
	else if(g2d_camera_type == G2D_CTRL_G2D_TCON)
	{
	    /*TCON ARGB-->YUV*/
		ret = ioctl(hG2dCtrl->g2d_fd , G2D_CMD_BITBLT_H ,(unsigned long)(&hG2dCtrl->mG2dTcon.mG2dFeature.info.blt));
	}
	else
	{
		/*ARGB + ARGB -----> ARGB*/
		ret = ioctl(hG2dCtrl->g2d_fd , G2D_CMD_BLD_H ,(unsigned long)(&hG2dCtrl->mG2dBld.info));
	}

	
	if(ret < 0)
	{
		dzlog_error("hG2dCtrl ioctl error");
		return -1;
	}

	return ret;
}

void  G2dCleanUp(G2dCtrlHandle hG2dCtrl)
{

	for(int i = 0; i < G2D_CTRL_TOTAL; i++)
	{
		if(hG2dCtrl->mG2dFeature[i].usedFlag == true)
		{
			munmap(hG2dCtrl->mG2dFeature[i].dst_ion.virt_addr, hG2dCtrl->mG2dFeature[i].out_size );
			ion_memory_release(hG2dCtrl->mG2dFeature[i].info.blt.dst_image_h.fd);
			munmap(hG2dCtrl->mG2dFeature[i].src_ion.virt_addr, hG2dCtrl->mG2dFeature[i].in_size );
			ion_memory_release(hG2dCtrl->mG2dFeature[i].info.blt.src_image_h.fd);

		}
	}
	close(hG2dCtrl->ion_fd);
	close(hG2dCtrl->g2d_fd);

	dzlog_info("G2dCleanUp ...");

}
