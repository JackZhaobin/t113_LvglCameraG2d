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

	mCameraParam.camera_index = 0;
	mCameraParam.isDefault = true;
	mCameraParam.sensor_type = -1;
	mCameraParam.ispId = -1;
	mCameraParam.win_width = 640;
	mCameraParam.win_height = 480;
	mCameraParam.fps = 25;
	mCameraParam.photo_num = 5; //For test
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


	if (cap.capabilities & V4L2_CAP_VIDEO_CAPTURE_MPLANE)
	{
		mCameraParam.driver_type = V4L2_CAP_VIDEO_CAPTURE_MPLANE;
	}
	else
	{
		dzlog_info(" %s is not a capture device.\n", VIDEO_DEV_NODE);
		close(mCameraParam.videofd);
		return NULL;
	}


	memset(&inp, 0, sizeof(inp));
	inp.index = 0;
	inp.type = V4L2_INPUT_TYPE_CAMERA;
	if (ioctl(mCameraParam.videofd, VIDIOC_S_INPUT, &inp) < 0) {
		dzlog_error(" VIDIOC_S_INPUT failed! s_input: %d\n", inp.index);
		close(mCameraParam.videofd);
		return NULL;
	}

	dzlog_info("****************************109****************************\n");
	/* set streaming parameters */
	memset(&parms, 0, sizeof(struct v4l2_streamparm));
	if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
		parms.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	else
		parms.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	parms.parm.capture.timeperframe.numerator = 1;
	parms.parm.capture.timeperframe.denominator = mCameraParam.fps;
	if (ioctl(mCameraParam.videofd, VIDIOC_S_PARM, &parms) < 0) {
		dzlog_error(" Setting streaming parameters failed, numerator:%d denominator:%d\n",
			   parms.parm.capture.timeperframe.numerator,
			   parms.parm.capture.timeperframe.denominator);
		close(mCameraParam.videofd);
		return NULL;
	}

	dzlog_info("****************************126****************************\n");
	/* get streaming parameters */
	memset(&parms, 0, sizeof(struct v4l2_streamparm));
	if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
		parms.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	else
		parms.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	if (ioctl(mCameraParam.videofd, VIDIOC_G_PARM, &parms) < 0) {
		dzlog_error(" Get streaming parameters failed!\n");
	}

	/* set the data format */
	memset(&fmt, 0, sizeof(struct v4l2_format));
	if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE) {
		fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
		fmt.fmt.pix_mp.width = mCameraParam.win_width;
		fmt.fmt.pix_mp.height = mCameraParam.win_height;
		fmt.fmt.pix_mp.pixelformat = mCameraParam.pixelformat;
		fmt.fmt.pix_mp.field = V4L2_FIELD_NONE;
	} else {
		fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
		fmt.fmt.pix.width = mCameraParam.win_width;
		fmt.fmt.pix.height = mCameraParam.win_height;
		fmt.fmt.pix.pixelformat = mCameraParam.pixelformat;
		fmt.fmt.pix.field = V4L2_FIELD_NONE;
	}
	dzlog_info("****************************152****************************\n");

	if (ioctl(mCameraParam.videofd, VIDIOC_S_FMT, &fmt) < 0) {
		dzlog_error(" setting the data format failed!\n");
		close(mCameraParam.videofd);
		return NULL;
	}

	if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE) {
		mCameraParam.win_width = fmt.fmt.pix_mp.width;
		mCameraParam.win_height = fmt.fmt.pix_mp.height;

		if (ioctl(mCameraParam.videofd, VIDIOC_G_FMT, &fmt) < 0)
			dzlog_error(" get the data format failed!\n");

		mCameraParam.nplanes = fmt.fmt.pix_mp.num_planes;
	} else {
		mCameraParam.win_width = fmt.fmt.pix.width;
		mCameraParam.win_height = fmt.fmt.pix.height;
	}

	dzlog_info("****************************173****************************\n");
	/* Initiate Memory Mapping or User Pointer I/O */
	memset(&req, 0, sizeof(struct v4l2_requestbuffers));
	req.count = 3;
	if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
		req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	else
		req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	req.memory = V4L2_MEMORY_MMAP;
	if (ioctl(mCameraParam.videofd, VIDIOC_REQBUFS, &req) < 0) {
		dzlog_error(" VIDIOC_REQBUFS failed\n");
		close(mCameraParam.videofd);
		return NULL;
	}

	/* Query the status of a buffers */
	mCameraParam.buf_count = req.count;

	mCameraParam.buffers = calloc(req.count, sizeof(struct buffer));
	for (n_buffers = 0; n_buffers < req.count; ++n_buffers) {
		memset(&buf, 0, sizeof(struct v4l2_buffer));
		if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
			buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
		else
			buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
		buf.memory = V4L2_MEMORY_MMAP;
		buf.index = n_buffers;
		if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE) {
			buf.length = mCameraParam.nplanes;
			buf.m.planes = (struct v4l2_plane *)calloc(buf.length, sizeof(struct v4l2_plane));
		}

		if (ioctl(mCameraParam.videofd, VIDIOC_QUERYBUF, &buf) == -1) {
			dzlog_error(" VIDIOC_QUERYBUF error\n");

			if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
				free(buf.m.planes);
			free(mCameraParam.buffers);

			close(mCameraParam.videofd);

			return NULL;
		}

		if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE) {
			for (int i = 0; i < mCameraParam.nplanes; i++) {
				mCameraParam.buffers[n_buffers].length[i] = buf.m.planes[i].length;
				mCameraParam.buffers[n_buffers].start[i] = mmap(NULL , buf.m.planes[i].length,
								      PROT_READ | PROT_WRITE, \
								      MAP_SHARED , mCameraParam.videofd, \
								      buf.m.planes[i].m.mem_offset);
			}
			free(buf.m.planes);
		} else {
			mCameraParam.buffers[n_buffers].length[0] = buf.length;
			mCameraParam.buffers[n_buffers].start[0] = mmap(NULL , buf.length,
							      PROT_READ | PROT_WRITE, \
							      MAP_SHARED , mCameraParam.videofd, \
							      buf.m.offset);
		}
	}

	/* Exchange a buffer with the driver */
	for (n_buffers = 0; n_buffers < req.count; n_buffers++) {
		memset(&buf, 0, sizeof(struct v4l2_buffer));
		if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
			buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
		else
			buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
		buf.memory = V4L2_MEMORY_MMAP;
		buf.index = n_buffers;
		if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE) {
			buf.length = mCameraParam.nplanes;
			buf.m.planes = (struct v4l2_plane *)calloc(buf.length, sizeof(struct v4l2_plane));
		}

		if (ioctl(mCameraParam.videofd, VIDIOC_QBUF, &buf) == -1) {
			dzlog_error(" VIDIOC_QBUF error\n");

			if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
				free(buf.m.planes);
			free(mCameraParam.buffers);

			close(mCameraParam.videofd);
			return NULL;
		}
		if (mCameraParam.driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
			free(buf.m.planes);
	}


	//memcpy(&mCameraParam.buf, &buf, sizeof(buf));


	return &mCameraParam;

}


/*
 *
 */
int DvpCameraStreamOn(DvpCameraParamHandle hCameraParam)
{
	int ret       = 0, cnt = 0, i = 0;
	enum v4l2_buf_type type;
	//struct v4l2_buffer *pBuf = NULL;

	struct v4l2_buffer buf;

	struct timeval tv;

	struct timespec    start, end; // 定义起始和结束时间
	double             elapsed_time;
	fd_set fds;

	type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	dzlog_info(" VIDIOC_STREAMON");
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

	//pBuf = &hCameraParam->buf;

	memset(&buf, 0, sizeof(struct v4l2_buffer));
	if (hCameraParam->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE)
		buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	else
		buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

	buf.memory = V4L2_MEMORY_MMAP;
	if (hCameraParam->driver_type == V4L2_CAP_VIDEO_CAPTURE_MPLANE) {
		buf.length = hCameraParam->nplanes;
		buf.m.planes = (struct v4l2_plane *)calloc(hCameraParam->nplanes, sizeof(struct v4l2_plane));
	}


#if  0
	while(i++ < 10)
	{

		tv.tv_sec = 2;
		tv.tv_usec = 0;

		clock_gettime(CLOCK_MONOTONIC, &start);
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

		clock_gettime(CLOCK_MONOTONIC, &end);
		elapsed_time = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
		dzlog_info("Dvp stream on, one pic take times: %.9fs, cnt = %d", elapsed_time, cnt++);

		/* dqbuf */
		ret = ioctl(hCameraParam->videofd, VIDIOC_DQBUF, &buf);
		if (ret == 0)
			dzlog_info("*****DQBUF[%d] FINISH*****\n", buf.index);
		else
			dzlog_error("****DQBUF FAIL*****\n");



		/*保存到文件*/
		dzlog_info("index: %d, bytesused;%d", buf.index, hCameraParam->buffers[buf.index].length[0]);
		//writeFile(SAVE_VIDEO_FILE_NAME, hCameraParam->buffers[buf.index].start[0],  buf.bytesused);
		writeFile(SAVE_VIDEO_FILE_NAME, hCameraParam->buffers[buf.index].start[0],  hCameraParam->buffers[buf.index].length[0]);

		/* qbuf */
		if (ioctl(hCameraParam->videofd, VIDIOC_QBUF, &buf) == 0)
			dzlog_info("************QBUF[%d] FINISH**************\n", buf.index);
		else
			dzlog_error("*****QBUF FAIL*****\n");
	}
#endif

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

	dzlog_info(" DvpCameraDeInit  ...");


	type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	dzlog_info(" VIDIOC_STREAMOFF");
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
