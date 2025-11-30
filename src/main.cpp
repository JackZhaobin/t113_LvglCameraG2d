

#include <Global.h>
#include "App.h"
#include "RunLvglThrd.h"
#include "PeriodEventThrd.h"
#include "RunDvpCameraThrd.h"
#include "RunUsbCameraThrd.h"
#include "EncoderNetThrd.h"
#include "TconEncoderThrd.h"
#include "VideoSyncThrd.h"



SysRunParamHandle      ghSysRunParam = NULL;

// 清理函数
void cleanup()
{

	dzlog_info("Cleaning up...\n");
	if(ghSysRunParam != NULL)
	{
		G2dCtrlHandle        hG2dCtrl = ghSysRunParam->hG2dCtrl;
		G2dCleanUp(hG2dCtrl);
	}

    // 可以在此处添加资源释放代码，如关闭文件、释放内存等
}

// 信号处理函数
void signal_handler(int signum) {
	dzlog_error("KILLED %d\n", signum);
    cleanup();  // 执行清理操作
   // exit(signum);  // 退出程序，传递信号值

    // 取消当前信号的处理程序
    signal(signum, SIG_DFL);
    
    // 重新引发同样的信号
    raise(signum);
}


int main()
{

#define		MAX_THRD_NUMB	8

	unsigned int		   i, uiThrdCnt=0;
	int                    iError;
	pthread_t	 		   tid[MAX_THRD_NUMB];
	SysRunParamHandle      hSysRunParam = NULL;


	printf( "verison : 2025-08-31v03  \n");


	iError = dzlog_init("./zlog.conf", "HzhyDzlog");
	if(iError < 0)
	{
		printf( "Failed to dzlog_init\n");
		return -1;
	}

	HzhyShowCurrentDate();
	// 注册正常退出时执行的清理函数
	atexit(cleanup);

	// 注册异常信号处理函数
	signal(SIGSEGV, signal_handler);  // 捕获段错误（Segmentation Fault）
	signal(SIGABRT, signal_handler);  // 捕获程序中止信号

	hSysRunParam = SystemCreate();

	/**/

	// if (pthread_create(&tid[uiThrdCnt++], NULL, TconEncoderThrdFxn, (void *)hSysRunParam) < 0)
	// {
	// 	dzlog_error( "Failure to create thread");
	// 	return -5;
	// }

	// if (pthread_create(&tid[uiThrdCnt++], NULL, EncoderNetThrdFxn, (void *)hSysRunParam) < 0)
	// {
	// 	dzlog_error( "Failure to create thread");
	// 	return -5;
	// }

		
	
	if (pthread_create(&tid[uiThrdCnt++], NULL, RunLvglThrdFxn, (void *)hSysRunParam) < 0)
	{
		dzlog_error( "Failure to create thread");
		return -5;
	}

	/*
	 *
	 */
	// if (pthread_create(&tid[uiThrdCnt++], NULL, PeriodEventThrdFxn, (void *)hSysRunParam) < 0)
	// {
	// 	dzlog_error( "Failure to create thread");
	// 	return -5;
	// }

	if (pthread_create(&tid[uiThrdCnt++], NULL, VideoSyncThrdFxn, (void *)hSysRunParam) < 0)
	{
		dzlog_error( "Failure to create thread");
		return -5;
	}
	sleep(5);
	/*
	 *
	 */
	 
	// if (pthread_create(&tid[uiThrdCnt++], NULL, RunDvpCameraThrdFxn, (void *)hSysRunParam) < 0)
	// {
	// 	dzlog_error( "Failure to create thread");
	// 	return -5;
	// }


	// /*
	//  *
	//  */
	 
	// if (pthread_create(&tid[uiThrdCnt++], NULL, RunUsbCameraThrdFxn, (void *)hSysRunParam) < 0)
	// {
	// 	dzlog_error( "Failure to create thread");
	// 	return -5;
	// }

	dzlog_info( "");
	sleep(5);
	ghSysRunParam = hSysRunParam;

	dzlog_info("");
	/*等待线程退出*/
	for(i=0; i<uiThrdCnt; i++)
	{
		pthread_join(tid[i], NULL);
	}


	return 0;

}
