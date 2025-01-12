/*
 * G2dModule.c
 *
 *  Created on: 2024年12月27日
 *      Author: 86150
 */

#include "G2dModule.h"

int fd;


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

	return hG2dCtrl;
}

/*
 *
 */
void G2dCtrlDestroy(G2dCtrlHandle hG2dCtrl)
{
	SAFT_FREE(hG2dCtrl);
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
	int ion_fd = fd;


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
int G2dCtrlInit(G2dCtrlHandle hG2dCtrl, G2dModeSettingHandle hG2dModeSetting)
{
	int          ret    = 0;
	uint32_t 	 in_size, out_size;
	int          src_fd = 0, dst_fd = 0;

	static int   g2d_fd = 0, i = 0;


	hG2dCtrl->is_lbc = hG2dModeSetting->is_lbc;

	hG2dCtrl->info.blt.flag_h = hG2dModeSetting->flag_h;

	hG2dCtrl->info.blt.src_image_h.format      = hG2dModeSetting->src_image_h_format;
	hG2dCtrl->info.blt.src_image_h.width       = hG2dModeSetting->src_image_h_width;
	hG2dCtrl->info.blt.src_image_h.height      = hG2dModeSetting->src_image_h_height;
	hG2dCtrl->info.blt.src_image_h.clip_rect.x = hG2dModeSetting->src_image_h_clip_rect_x;
	hG2dCtrl->info.blt.src_image_h.clip_rect.y = hG2dModeSetting->src_image_h_clip_rect_y;
	hG2dCtrl->info.blt.src_image_h.clip_rect.w = hG2dModeSetting->src_image_h_clip_rect_w;
	hG2dCtrl->info.blt.src_image_h.clip_rect.h = hG2dModeSetting->src_image_h_clip_rect_h;

	hG2dCtrl->info.blt.dst_image_h.format      = hG2dModeSetting->dst_image_h_format;
	hG2dCtrl->info.blt.dst_image_h.width       = hG2dModeSetting->dst_image_h_width;
	hG2dCtrl->info.blt.dst_image_h.height      = hG2dModeSetting->dst_image_h_height;
	hG2dCtrl->info.blt.dst_image_h.clip_rect.x = hG2dModeSetting->dst_image_h_clip_rect_x;
	hG2dCtrl->info.blt.dst_image_h.clip_rect.y = hG2dModeSetting->dst_image_h_clip_rect_y;
	hG2dCtrl->info.blt.dst_image_h.clip_rect.w = hG2dModeSetting->dst_image_h_clip_rect_w;
	hG2dCtrl->info.blt.dst_image_h.clip_rect.h = hG2dModeSetting->dst_image_h_clip_rect_h;


	in_size  = hG2dCtrl->info.blt.src_image_h.width * hG2dCtrl->info.blt.src_image_h.height * 4;
	out_size = hG2dCtrl->info.blt.dst_image_h.width * hG2dCtrl->info.blt.dst_image_h.height * 4;

	src_fd = ion_memory_request(&hG2dCtrl->src_ion, in_size);
	dst_fd = ion_memory_request(&hG2dCtrl->dst_ion, out_size);

	dzlog_info("src_fd = %d, dst_fd = %d", src_fd, dst_fd);

	hG2dCtrl->info.blt.src_image_h.fd = src_fd;
	hG2dCtrl->info.blt.dst_image_h.fd = dst_fd;

	hG2dCtrl->in_size  = in_size;
	hG2dCtrl->out_size = out_size;


	if(i == 0)
	{
		g2d_fd =  open("/dev/g2d", O_RDWR);
		if(g2d_fd <= 0)
		{
			dzlog_error("open /dev/g2d failed!");
			return NULL;
		}

		dzlog_info("open /dev/g2d success, open time[%d]", i);
		i++;
		fd =  g2d_fd;
	}

	hG2dCtrl->g2d_fd  = g2d_fd;


	return ret;
}


int G2dCtrlDeinit(G2dCtrlHandle hG2dCtrl)
{
	int ret;
	static int i = 0;

	munmap(hG2dCtrl->dst_ion.virt_addr, hG2dCtrl->out_size);
	munmap(hG2dCtrl->src_ion.virt_addr, hG2dCtrl->in_size);

	ion_memory_release(hG2dCtrl->info.blt.src_image_h.fd);
	ion_memory_release(hG2dCtrl->info.blt.dst_image_h.fd);

	if(i++ >= MAX_G2D_NUM)
	{
		close(hG2dCtrl->g2d_fd);
	}


	return ret;
}

/*
 *
 */
int G2dCtrlUpdateSrc(G2dCtrlHandle hG2dCtrl, uint8_t *data, uint32_t size)
{
	int ret = 0;

	if(hG2dCtrl == NULL)
	{
		dzlog_error("hG2dCtrl is NULL");
		return -1;
	}

	memcpy(hG2dCtrl->src_ion.virt_addr, data, size);

	return ret;
}

/*
 *
 */
int G2dCtrlBlt(G2dCtrlHandle hG2dCtrl)
{
	int ret = 0;

	if(hG2dCtrl == NULL)
	{
		dzlog_error("hG2dCtrl is NULL");
		return -1;
	}

	ret = ioctl(hG2dCtrl->g2d_fd , G2D_CMD_BITBLT_H ,(unsigned long)(&hG2dCtrl->info.blt));
	if(ret < 0)
	{
		dzlog_error("hG2dCtrl ioctl error");
		return -1;
	}

	return ret;
}
