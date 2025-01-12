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


int DvpCameraInit()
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

	int n_buffers = 0;
	int index = 0;

	mCameraParam.camera_index = 0;
	mCameraParam.isDefault = true;
	mCameraParam.sensor_type = -1;
	mCameraParam.ispId = -1;
	mCameraParam.win_width = 640;
	mCameraParam.win_height = 480;
	mCameraParam.fps = 25;
	mCameraParam.photo_num = 5; //For test
	//mCameraParam.pixelformat = V4L2_PIX_FMT_NV21;
	mCameraParam.pixelformat = V4L2_PIX_FMT_NV61;
	mCameraParam.memory = V4L2_MEMORY_MMAP;

	mCameraParam.videofd = open(VIDEO_DEV_NODE, O_RDWR, 0);
	if (mCameraParam.videofd < 0)
	{
		dzlog_info(" open %s fail!!!\n", VIDEO_DEV_NODE);

		return -1;
	}

	memset(&cap, 0, sizeof(cap));
	if (ioctl(mCameraParam.videofd, VIDIOC_QUERYCAP, &cap) < 0) {
		dzlog_info(" Query device capabilities fail!!!\n");
	} else {
		dzlog_info(" Querey device capabilities succeed\n");
		dzlog_info(" cap.driver=%s\n", cap.driver);
		dzlog_info(" cap.card=%s\n", cap.card);
		dzlog_info(" cap.bus_info=%s\n", cap.bus_info);
		dzlog_info(" cap.version=0x%08x\n", cap.version);
		dzlog_info(" cap.capabilities=0x%08x\n", cap.capabilities);
	}


	if ((cap.capabilities & (V4L2_CAP_VIDEO_CAPTURE | V4L2_CAP_VIDEO_CAPTURE_MPLANE)) <= 0)
	{
		dzlog_info(" The device is not supports the Video Capture interface!!!\n");
		close(mCameraParam.videofd);
		return -1;
	}

	if (cap.capabilities & V4L2_CAP_VIDEO_CAPTURE_MPLANE)
	{
		mCameraParam.driver_type = V4L2_CAP_VIDEO_CAPTURE_MPLANE;
	}
	else if (cap.capabilities & V4L2_CAP_VIDEO_CAPTURE)
	{
		mCameraParam.driver_type = V4L2_CAP_VIDEO_CAPTURE;
	}
	else
	{
		dzlog_info(" %s is not a capture device.\n", VIDEO_DEV_NODE);
		close(mCameraParam.videofd);
		return -1;
	}


	/* 3.select the current video input */
	memset(&inp, 0, sizeof(inp));
	inp.index = 0;
	inp.type = V4L2_INPUT_TYPE_CAMERA;
	if (ioctl(mCameraParam.videofd, VIDIOC_S_INPUT, &inp) < 0)
	{
		dzlog_info(" VIDIOC_S_INPUT failed! s_input: %d\n", inp.index);
		close(mCameraParam.videofd);
		return -1;
	}

	fmtdesc.index = 0;
	fmtdesc.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;

	/* 4 -- 5 -- 6*/
#if 0
	while (ioctl(mCameraParam.videofd, VIDIOC_ENUM_FMT, &fmtdesc) == 0)
	{
		/* save image formats */
		if (get_format_name(fmtdesc.pixelformat) != NULL) {
			memcpy(support_fmt[index].name, fmtdesc.description, sizeof(fmtdesc.description));
			support_fmt[index].fourcc = fmtdesc.pixelformat;

			dzlog_info(" format index = %d, name = %s\n", index, get_format_name(fmtdesc.pixelformat));
			index++;
		}
		fmtdesc.index++;
	}
#endif

	/* 7.set streaming parameters */
	memset(&parms, 0, sizeof(struct v4l2_streamparm));

	parms.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	parms.parm.capture.timeperframe.numerator = 1;
	parms.parm.capture.timeperframe.denominator = 25; //25 帧
	if (ioctl(mCameraParam.videofd, VIDIOC_S_PARM, &parms) < 0)
	{
		dzlog_error(" Setting streaming parameters failed, numerator:%d denominator:%d\n",
			   parms.parm.capture.timeperframe.numerator,
			   parms.parm.capture.timeperframe.denominator);
		close(mCameraParam.videofd);
		return -1;
	}

	//Need
	//ion_alloc_open();


	/* 8.get streaming parameters */

	/* 9.set the data format */
	memset(&fmt, 0, sizeof(struct v4l2_format));
	fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	fmt.fmt.pix_mp.width = mCameraParam.win_width;
	fmt.fmt.pix_mp.height = mCameraParam.win_height;
	fmt.fmt.pix_mp.pixelformat = mCameraParam.pixelformat;
	fmt.fmt.pix_mp.field = V4L2_FIELD_NONE;
	if (ioctl(mCameraParam.videofd, VIDIOC_S_FMT, &fmt) < 0)
	{
		dzlog_error(" setting the data format failed!\n");
		close(mCameraParam.videofd);
		return -1;
	}

	if (ioctl(mCameraParam.videofd, VIDIOC_G_FMT, &fmt) < 0)
	{

	}
	else
	{
		mCameraParam.nplanes = fmt.fmt.pix_mp.num_planes;
	}


	/* 10.Initiate Memory Mapping or User Pointer I/O */
	memset(&req, 0, sizeof(struct v4l2_requestbuffers));
	req.count = 3;
	req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	req.memory = mCameraParam.memory;

	if (ioctl(mCameraParam.videofd, VIDIOC_REQBUFS, &req) < 0)
	{
		dzlog_error(" VIDIOC_REQBUFS failed\n");
		close(mCameraParam.videofd);
		return -1;
	}

	/* Query the status of a buffers */
	mCameraParam.buf_count = req.count;
	dzlog_info(" reqbuf number is %d\n", mCameraParam.buf_count);
	mCameraParam.buffers = calloc(req.count, sizeof(struct buffer));

	for (n_buffers = 0; n_buffers < req.count; ++n_buffers)
	{
		memset(&buf, 0, sizeof(struct v4l2_buffer));

		buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
		buf.memory = mCameraParam.memory;
		buf.index = n_buffers;
		if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
		{
			buf.length = mCameraParam.nplanes;
			buf.m.planes = (struct v4l2_plane *)calloc(buf.length, sizeof(struct v4l2_plane));
		}

		if (ioctl(mCameraParam.videofd, VIDIOC_QUERYBUF, &buf) == -1)
		{
			dzlog_error(" VIDIOC_QUERYBUF error\n");

			if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
				free(buf.m.planes);
			free(mCameraParam.buffers);
			close(mCameraParam.videofd);

			return -1;
		}

		switch(mCameraParam.memory)
		{
			case V4L2_MEMORY_MMAP:
				if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
				{
					for (int i = 0; i < mCameraParam.nplanes; i++)
					{
						mCameraParam.buffers[n_buffers].length[i] = buf.m.planes[i].length;
						mCameraParam.buffers[n_buffers].start[i] = mmap(NULL , buf.m.planes[i].length,
										 PROT_READ | PROT_WRITE,  MAP_SHARED , mCameraParam.videofd, buf.m.planes[i].m.mem_offset);

						dzlog_info(" map buffer index: %d, mem: %p, len: %x, offset: %x\n",
							n_buffers, mCameraParam.buffers[n_buffers].start[i], buf.m.planes[i].length,
								buf.m.planes[i].m.mem_offset);
					}

					free(buf.m.planes);
				}
				else
				{
					mCameraParam.buffers[n_buffers].length[0] = buf.length;
					mCameraParam.buffers[n_buffers].start[0] = mmap(NULL , buf.length, PROT_READ | PROT_WRITE, \
								 MAP_SHARED , mCameraParam.videofd, buf.m.offset);
					dzlog_info(" map buffer index: %d, mem: %p, len: %x, offset: %x\n", n_buffers, mCameraParam.buffers[n_buffers].start[0], buf.length, buf.m.offset);
				}
				break;

			default:
				break;
		}
	}


	/* 11.Exchange a buffer with the driver */
	for (n_buffers = 0; n_buffers < req.count; n_buffers++)
	{
		memset(&buf, 0, sizeof(struct v4l2_buffer));
		buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
		buf.memory = mCameraParam.memory;
		buf.index = n_buffers;
		if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
		{
			buf.length = mCameraParam.nplanes;
			buf.m.planes = (struct v4l2_plane *)calloc(buf.length, sizeof(struct v4l2_plane));
		}
		switch(mCameraParam.memory)
		{
			case V4L2_MEMORY_MMAP:
				break;
		}
		if (ioctl(mCameraParam.videofd, VIDIOC_QBUF, &buf) == -1) {
			dzlog_error(" VIDIOC_QBUF error\n");

			if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
				free(buf.m.planes);
			free(mCameraParam.buffers);

			close(mCameraParam.videofd);
			return -1;
		}
		if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
			free(buf.m.planes);
	}

	return ret;

}



int DvopCameraGetPic(DvpCameraParamHandle hCameraParam)
{
	int ret       = 0;
	enum v4l2_buf_type type;
	struct timeval tv;
	fd_set fds;
	struct v4l2_buffer buf;
	int np = 0;
	long long streamon_time;
	long long timestamp_now, timestamp_save;
	char source_data_path[128];
	char bmp_data_path[128];
	int i;
	int width, height;
	FILE *fp = NULL;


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

	memset(&buf, 0, sizeof(struct v4l2_buffer));
	buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;

	buf.memory = hCameraParam->memory;

	buf.length = hCameraParam->nplanes;
	buf.m.planes = (struct v4l2_plane *)calloc(hCameraParam->nplanes, sizeof(struct v4l2_plane));

	while(1)
	{

		tv.tv_sec = 2;
		tv.tv_usec = 0;

		FD_ZERO(&fds);
		FD_SET(hCameraParam->videofd, &fds);
		ret = select(hCameraParam->videofd + 1, &fds, NULL, NULL, &tv);
		if (ret == -1)
		{
			dzlog_error(" select error\n");
			continue;
		}
		else if (ret == 0)
		{
			dzlog_error(" camera%d select timeout,end capture thread!\n", hCameraParam->camera_index);
			ret = -1;
			break;
		}

		/* dqbuf */
		ret = ioctl(hCameraParam->videofd, VIDIOC_DQBUF, &buf);
		if (ret == 0)
			dzlog_info("*****DQBUF[%d] FINISH*****\n", buf.index);
		else
			dzlog_error("****DQBUF FAIL*****\n");


		if (hCameraParam->win_width * hCameraParam->win_height * 1.5 < buf.bytesused)
		{
			width  = ALIGN_16B(hCameraParam->win_width);
			height = ALIGN_16B(hCameraParam->win_height);
		}
		else
		{
			width  = hCameraParam->win_width;
			height = hCameraParam->win_height;
		}

		/*保存到文件*/
		writeFile(SAVE_VIDEO_FILE_NAME, hCameraParam->buffers[buf.index].start[0],  buf.bytesused);

		/* qbuf */
		if (ioctl(hCameraParam->videofd, VIDIOC_QBUF, &buf) == 0)
			dzlog_info("************QBUF[%d] FINISH**************\n", buf.index);
		else
			dzlog_error("*****QBUF FAIL*****\n");

		np++;

	}


	return ret;
}
