/*
 * DvpCameraModule.c
 *
 *  Created on: 2024年12月27日
 *      Author: 86150
 */

#include "Global.h"
#include "DvpCameraModule.h"

/*
 *
 */
DvpCameraParamObj mCameraParam;

#define SAVE_VIDEO_FILE_NAME "dvpCamera_640_48_nv61.bin"
#define VIDEO_DEV_NODE       "/dev/video0"


DvpCameraParamHandle DvpCameraInit()
{
	int    ret = 0;

	struct v4l2_capability cap;      /* Query device capabilities */
	struct v4l2_fmtdesc fmtdesc;     /* Enumerate image formats */
	struct v4l2_frmsizeenum frmsize; /* Enumerate frame sizes */
	struct v4l2_frmivalenum ival;	/* Enumerate fps */
	struct v4l2_format fmt;          /* try a format */
	struct v4l2_input inp;           /* select the current video input */
	struct v4l2_streamparm parms;    /* set streaming parameters */
	struct v4l2_requestbuffers req;  /* Initiate Memory Mapping or User Pointer I/O */
	struct v4l2_buffer buf;          /* Query the status of a buffer */
	long long result = -1;

	int n_buffers = 0;
	int index = 0;

	DvpCameraParamHandle camera = &mCameraParam;

	camera->camera_index = 0;
	camera->isDefault = true;
	camera->sensor_type = -1;
	camera->ispId = -1;
	camera->win_width = 640;
	camera->win_height = 480;
	camera->fps = 30;
	camera->photo_num = 200; //For test
	camera->pixelformat = V4L2_PIX_FMT_NV61;
	camera->memory = V4L2_MEMORY_MMAP;

	dzlog_info("1.open video");

	/*1.open video*/
	camera->videofd = open(VIDEO_DEV_NODE, O_RDWR, 0);
	if (camera->videofd < 0)
	{
		dzlog_info(" open %s fail!!!\n", VIDEO_DEV_NODE);

		return -1;
	}

	dzlog_info("2.query cap");
	
	/*2. query*/
	memset(&cap, 0, sizeof(cap));
	if (ioctl(camera->videofd, VIDIOC_QUERYCAP, &cap) < 0) {
		dzlog_info(" Query device capabilities fail!!!\n");
	} else {
		dzlog_info(" Querey device capabilities succeed\n");
		dzlog_info(" cap.driver=%s\n", cap.driver);
		dzlog_info(" cap.card=%s\n", cap.card);
		dzlog_info(" cap.bus_info=%s\n", cap.bus_info);
		dzlog_info(" cap.version=0x%08x\n", cap.version);
		dzlog_info(" cap.capabilities=0x%08x\n", cap.capabilities);
	}


	if (cap.capabilities & V4L2_CAP_VIDEO_CAPTURE_MPLANE)
	{
		camera->driver_type = V4L2_CAP_VIDEO_CAPTURE_MPLANE;
	}
	else
	{
		dzlog_info(" %s is not a capture device.\n", VIDEO_DEV_NODE);
		close(camera->videofd);
		return NULL;
	}

	dzlog_info("3.set input");
	
	/* set input */
	memset(&inp, 0, sizeof(inp));
	inp.index = 0;
	inp.type = V4L2_INPUT_TYPE_CAMERA;
	if (ioctl(camera->videofd, VIDIOC_S_INPUT, &inp) < 0) {
		dzlog_error(" VIDIOC_S_INPUT failed! s_input: %d\n", inp.index);
		close(camera->videofd);
		return NULL;
	}

	dzlog_info("4.set streaming parameters");

	/*4. set streaming parameters */
	memset(&parms, 0, sizeof(struct v4l2_streamparm));
	if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
		parms.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	else
		parms.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	parms.parm.capture.timeperframe.numerator = 1;
	parms.parm.capture.timeperframe.denominator = camera->fps;
	if (ioctl(camera->videofd, VIDIOC_S_PARM, &parms) < 0) {
		dzlog_error(" Setting streaming parameters failed, numerator:%d denominator:%d\n",
			   parms.parm.capture.timeperframe.numerator,
			   parms.parm.capture.timeperframe.denominator);
		close(camera->videofd);
		return NULL;
	}

	dzlog_info("5. get streaming parameters");
	/*5. get streaming parameters */
	memset(&parms, 0, sizeof(struct v4l2_streamparm));
	if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
		parms.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	else
		parms.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	if (ioctl(camera->videofd, VIDIOC_G_PARM, &parms) < 0) {
		dzlog_error(" Get streaming parameters failed!\n");
	}

	dzlog_info("6. set the data format");

	/*6. set the data format */
	memset(&fmt, 0, sizeof(struct v4l2_format));
	if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE) {
		fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
		fmt.fmt.pix_mp.width = camera->win_width;
		fmt.fmt.pix_mp.height = camera->win_height;
		fmt.fmt.pix_mp.pixelformat = camera->pixelformat;
		fmt.fmt.pix_mp.field = V4L2_FIELD_NONE;
	} else {
		fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
		fmt.fmt.pix.width = camera->win_width;
		fmt.fmt.pix.height = camera->win_height;
		fmt.fmt.pix.pixelformat = camera->pixelformat;
		fmt.fmt.pix.field = V4L2_FIELD_NONE;
	}
	

	if (ioctl(camera->videofd, VIDIOC_S_FMT, &fmt) < 0) {
		dzlog_error(" setting the data format failed!\n");
		close(camera->videofd);
		return NULL;
	}

	if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE) {
		camera->win_width = fmt.fmt.pix_mp.width;
		camera->win_height = fmt.fmt.pix_mp.height;

		if (ioctl(camera->videofd, VIDIOC_G_FMT, &fmt) < 0)
			dzlog_error(" get the data format failed!\n");

		camera->nplanes = fmt.fmt.pix_mp.num_planes;
	} else {
		camera->win_width = fmt.fmt.pix.width;
		camera->win_height = fmt.fmt.pix.height;
	}

	dzlog_info("7. Initiate Memory Mapping or User Pointer I/O");
	/*7. Initiate Memory Mapping or User Pointer I/O */
	memset(&req, 0, sizeof(struct v4l2_requestbuffers));
	req.count = 3;
	if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
		req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	else
		req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	req.memory = V4L2_MEMORY_MMAP;
	if (ioctl(camera->videofd, VIDIOC_REQBUFS, &req) < 0) {
		dzlog_error(" VIDIOC_REQBUFS failed\n");
		close(camera->videofd);
		return NULL;
	}

	dzlog_info("8. Query the status of a buffers");

	/*8. Query the status of a buffers */
	camera->buf_count = req.count;

	camera->buffers = calloc(req.count, sizeof(struct buffer));
	for (n_buffers = 0; n_buffers < req.count; ++n_buffers) {
		memset(&buf, 0, sizeof(struct v4l2_buffer));
		if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
			buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
		else
			buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
		buf.memory = V4L2_MEMORY_MMAP;
		buf.index = n_buffers;
		if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE) {
			buf.length = camera->nplanes;
			buf.m.planes = (struct v4l2_plane *)calloc(buf.length, sizeof(struct v4l2_plane));
		}

		if (ioctl(camera->videofd, VIDIOC_QUERYBUF, &buf) == -1) {
			dzlog_error(" VIDIOC_QUERYBUF error\n");

			if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
				free(buf.m.planes);
			free(camera->buffers);

			close(camera->videofd);

			return NULL;
		}

		if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE) {
			for (int i = 0; i < camera->nplanes; i++) {
				camera->buffers[n_buffers].length[i] = buf.m.planes[i].length;
				camera->buffers[n_buffers].start[i] = mmap(NULL , buf.m.planes[i].length,
								      PROT_READ | PROT_WRITE, \
								      MAP_SHARED , camera->videofd, \
								      buf.m.planes[i].m.mem_offset);
			}
			free(buf.m.planes);
		} else {
			camera->buffers[n_buffers].length[0] = buf.length;
			camera->buffers[n_buffers].start[0] = mmap(NULL , buf.length,
							      PROT_READ | PROT_WRITE, \
							      MAP_SHARED , camera->videofd, \
							      buf.m.offset);
		}
	}

	dzlog_info("9. Exchange a buffer with the driver ");

	/* 9. Exchange a buffer with the driver */
	for (n_buffers = 0; n_buffers < req.count; n_buffers++) {
		memset(&buf, 0, sizeof(struct v4l2_buffer));
		if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
			buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
		else
			buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
		buf.memory = V4L2_MEMORY_MMAP;
		buf.index = n_buffers;
		if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE) {
			buf.length = camera->nplanes;
			buf.m.planes = (struct v4l2_plane *)calloc(buf.length, sizeof(struct v4l2_plane));
		}

		if (ioctl(camera->videofd, VIDIOC_QBUF, &buf) == -1) {
			dzlog_error(" VIDIOC_QBUF error");

			if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
				free(buf.m.planes);
			free(camera->buffers);

			close(camera->videofd);
			return NULL;
		}
		if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
			free(buf.m.planes);
	}


	return &mCameraParam;

}


long long secs_to_msecs(long secs, long usecs)
{
	long long msecs;

	msecs = ((long long)usecs) / 1000 + ((long long)secs) * 1000;

	return msecs;
}


int capture_photo(DvpCameraParamHandle camera)
{
	enum v4l2_buf_type type;
	struct timeval tv;
	fd_set fds;
	struct v4l2_buffer buf;
	int ret = 0;
	int np = 0;
	long long streamon_time;
	long long timestamp_now, timestamp_save;
	char source_data_path[128];
	char bmp_data_path[128];
	int i;
	int width, height;
	FILE *fp = NULL;

	/* streamon */
	if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
		type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	else
		type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	if (ioctl(camera->videofd, VIDIOC_STREAMON, &type) == -1) {
		dzlog_error(" VIDIOC_STREAMON error! %s\n", strerror(errno));
		ret = -1;
		goto EXIT;
	} else
		dzlog_info(" stream on succeed\n");



	/* get stream on time */
	gettimeofday(&tv, NULL);
	streamon_time = secs_to_msecs(tv.tv_sec, tv.tv_usec);

	memset(&buf, 0, sizeof(struct v4l2_buffer));
	if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
		buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	else
		buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	buf.memory = camera->memory;
	if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE) {
		buf.length = camera->nplanes;
		buf.m.planes = (struct v4l2_plane *)calloc(camera->nplanes, sizeof(struct v4l2_plane));
	}

	while (np < camera->photo_num) {
		printf(" camera%d capture num is [%d]\n", camera->camera_index, np);

		/* wait for sensor capture data */
		tv.tv_sec = 2;
		tv.tv_usec = 0;

		FD_ZERO(&fds);
		FD_SET(camera->videofd, &fds);
		
		ret = select(camera->videofd + 1, &fds, NULL, NULL, &tv);
		if (ret == -1) 
		{
			dzlog_error(" select error\n");
			continue;
		} 
		else if (ret == 0) 
		{
			dzlog_error(" camera%d select timeout,end capture thread!\n", camera->camera_index);
			ret = -1;
			break;
		}

		/* dqbuf */
		ret = ioctl(camera->videofd, VIDIOC_DQBUF, &buf);
		if (ret == 0)
		{
			printf("*****DQBUF[%d] FINISH*****", buf.index);
		}
		else
		{
			dzlog_error("****DQBUF FAIL*****\n");
		}
			
		switch (camera->memory)
		{
			case V4L2_MEMORY_MMAP:
                break;
            case V4L2_MEMORY_USERPTR:
               
                break;
            case V4L2_MEMORY_DMABUF:
               
                break;
		}

		gettimeofday(&tv, NULL);
		timestamp_now = secs_to_msecs(tv.tv_sec, tv.tv_usec);
		if (np == 0) 
		{
			dzlog_info(" the time interval from the start to the first frame is %lld ms", timestamp_now - streamon_time);
			timestamp_save = timestamp_now;
		}
		printf(" the interval of two frames is %lld ms, np = %d\n", timestamp_now - timestamp_save, np);
		timestamp_save = timestamp_now;


		width = camera->win_width;
		height = camera->win_height;
		

		/* qbuf */
		if (ioctl(camera->videofd, VIDIOC_QBUF, &buf) == 0)
			printf("************QBUF[%d] FINISH**************\n", buf.index);
		else
			dzlog_error("*****QBUF FAIL*****\n");

		np++;
	}

	dzlog_info(" Capture thread finish\n");

	dzlog_info("***************************************************************\n");
	dzlog_info(" Query the actual frame rate.\n");
	//dzlog_info(" camera fps = %.1f.\n", measure_fps(camera->videofd));
	dzlog_info("***************************************************************\n");

	/* streamoff */
	if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
		type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	else
		type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	if (ioctl(camera->videofd, VIDIOC_STREAMOFF, &type) == -1)
		dzlog_error(" VIDIOC_STREAMOFF error! %s\n", strerror(errno));


EXIT:
	/* munmap camera->buffers */
	switch (camera->memory)
	{
        case V4L2_MEMORY_MMAP:
                if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
				{
                    for (int i = 0; i < camera->buf_count; ++i) 
					{
                        for (int j = 0; j < camera->nplanes; j++)
                        {
							if (munmap(camera->buffers[i].start[j], camera->buffers[i].length[j])) 
							{
							     printf("munmap error");
							     return -1;
							}
						}        
                    }
                }
				else
				{
                    for (int i = 0; i < camera->buf_count; ++i) 
					{
                        if (munmap(camera->buffers[i].start[0], camera->buffers[i].length[0])) 
						{
                             printf("munmap error");
                             return -1;
                        }
                    }
                }
                break;
				
       case V4L2_MEMORY_USERPTR:
				break;
				
       case V4L2_MEMORY_DMABUF:
			if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE){
				for (int i = 0; i < camera->buf_count; ++i) {
					for (int j = 0; j < camera->nplanes; j++) {
						//ion_free(camera->buffers[i].start[j]);
					}
				}
			}
			else
			{
				 for (int i = 0; i < camera->buf_count; ++i)
				 {
					// ion_free(camera->buffers[i].start[0]);
				 }
			}

			break;
			
        default:
            break;

    }
	/* free camera->buffers and close camera->videofd */
	dzlog_info(" close /dev/video%d\n", camera->camera_index);

	if (camera->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
		free(buf.m.planes);
	free(camera->buffers);
	close(camera->videofd);

	return ret;
}


/*
 *
 */
int DvpCameraStreamOn(DvpCameraParamHandle hCameraParam)
{
	int ret       = 0;
	enum v4l2_buf_type type;

	dzlog_info(" VIDIOC_STREAMON");


	type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	if (ioctl(hCameraParam->videofd, VIDIOC_STREAMON, &type) == -1)
	{
		dzlog_error(" VIDIOC_STREAMON error! %s\n", strerror(errno));
		ret = -1;
		return ret;
	}
	else
	{
		dzlog_info(" stream on succeed\n");
	}

	return ret;
}


/*
 *
 */
int DvpCameraDeInit(DvpCameraParamHandle hCameraParam)
{
	int                  ret = 0;
	struct v4l2_buffer  buf;
	enum v4l2_buf_type  type;

	dzlog_info(" VIDIOC_STREAMOFF");


	type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	if (ioctl(hCameraParam->videofd, VIDIOC_STREAMOFF, &type) == -1)
	{
		dzlog_info(" VIDIOC_STREAMOFF error! %s\n", strerror(errno));
	}

	/* munmap camera->buffers */
	if (hCameraParam->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
	{
		for (int i = 0; i < hCameraParam->buf_count; ++i)
		{
			for (int j = 0; j < hCameraParam->nplanes; j++)
			{
				munmap(hCameraParam->buffers[i].start[j], hCameraParam->buffers[i].length[j]);
			}
		}
	}
	else
	{
		for (int i = 0; i < hCameraParam->buf_count; i++)
		{
			munmap(hCameraParam->buffers[i].start[0], hCameraParam->buffers[i].length[0]);
		}

	}

	free(hCameraParam->buffers);
	close(hCameraParam->videofd);

	return     ret;
}
