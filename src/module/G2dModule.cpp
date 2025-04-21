/*
 * G2dModule.c
 *
 *  Created on: 2024年12月27日
 *      Author: 86150
 */

#include "G2dModule.h"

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


int G2dFeatureDeinit(G2dFeatureHandle hG2dFeature)
{
	munmap(hG2dFeature->dst_ion.virt_addr, hG2dFeature->out_size);
	munmap(hG2dFeature->src_ion.virt_addr, hG2dFeature->in_size);

	ion_memory_release(hG2dFeature->info.blt.src_image_h.fd);
	ion_memory_release(hG2dFeature->info.blt.dst_image_h.fd);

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

	ret = ioctl(hG2dCtrl->g2d_fd , G2D_CMD_BITBLT_H ,(unsigned long)(&hG2dFeature->info.blt));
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
