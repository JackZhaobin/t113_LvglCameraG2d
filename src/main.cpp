

#include <Global.h>
#include "RunLvglThrd.h"
#include "PeriodEventThrd.h"
#include "RunDvpCameraThrd.h"
#include "RunUsbCameraThrd.h"
#include "App.h"



int main()
{

#define		MAX_THRD_NUMB	8

	unsigned int		   i, uiThrdCnt=0;
	int                    iError;
	pthread_t	 		   tid[MAX_THRD_NUMB];
	SysRunParamHandle      hSysRunParam = NULL;

	iError = dzlog_init("./zlog.conf", "HzhyDzlog");
	if(iError < 0)
	{
		printf( "Failed to dzlog_init\n");
		return -1;
	}

	hSysRunParam = SystemInit();

	/**/
	if (pthread_create(&tid[uiThrdCnt++], NULL, RunLvglThrdFxn, (void *)hSysRunParam) < 0)
	{
		dzlog_error( "Failure to create thread");
		return -5;
	}

	/*
	 *
	 */
	if (pthread_create(&tid[uiThrdCnt++], NULL, PeriodEventThrdFxn, (void *)hSysRunParam) < 0)
	{
		dzlog_error( "Failure to create thread");
		return -5;
	}

	/*
	 *
	 */
	if (pthread_create(&tid[uiThrdCnt++], NULL, RunDvpCameraThrdFxn, (void *)hSysRunParam) < 0)
	{
		dzlog_error( "Failure to create thread");
		return -5;
	}


	/*
	 *
	 */
	if (pthread_create(&tid[uiThrdCnt++], NULL, RunUsbCameraThrdFxn, (void *)hSysRunParam) < 0)
	{
		dzlog_error( "Failure to create thread");
		return -5;
	}

	/*等待线程退出*/
	for(i=0; i<uiThrdCnt; i++)
	{
		pthread_join(tid[i], NULL);
	}


	return 0;

}
