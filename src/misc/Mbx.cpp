/*
 * Mbx.cpp
 *
 *  Created on: 2025年1月12日
 *      Author: 86150
 */


#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

#include <stdio.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <Mbx.h>


#define MBX_SAFE_FREE(x) 	{if(x != NULL) {free(x); x=NULL;}}

/*
 *
 */
MBX_Handle MBX_create(int number)
{
	MBX_Handle hMbx = NULL;

	// Check
	if(number > MBXBUF_MAXNUM)
	{
		printf("Error: Input maibox number is overflow\n");
		return NULL;
	}

	hMbx = (MBX_Handle) malloc(sizeof(MBX_Obj));
	if(hMbx == NULL)
	{
		printf("Error: Fail to allocate buffer\n");
		return NULL;
	}

	memset(hMbx, 0x0, sizeof(MBX_Obj));
	pthread_mutex_init(&(hMbx->lock), NULL);
	pthread_cond_init(&(hMbx->cond), NULL);

	hMbx->number = number; //MBX_BUF_NUM;
	hMbx->wpos = 0;
	hMbx->rpos = 0;
	hMbx->cnt = 0;
	hMbx->bFlush = 0;

	return hMbx;
}


/*
 *
 */
void MBX_reset(MBX_Handle hMbx, HzhyFreeNodeFxnType pFreeNodeFxn)
{
	int 	i;
	void 	*hNode;

	pthread_mutex_lock(&(hMbx->lock));

	// Free buffer
	if(pFreeNodeFxn != NULL)
	{
		for(i=0; i<hMbx->cnt; i++)
		{
			hNode = hMbx->buf[hMbx->rpos];
			pFreeNodeFxn(hNode);
			hMbx->rpos = (hMbx->rpos + 1) % hMbx->number;
		}
	}

	hMbx->wpos = 0;
	hMbx->rpos = 0;
	hMbx->cnt = 0;
	hMbx->bFlush = 0;

	pthread_mutex_unlock(&(hMbx->lock));
}


/*
 *
 */
void MBX_delete(MBX_Handle hMbx, HzhyFreeNodeFxnType pFreeNodeFxn)
{
	int 	i;
	void 	*hNode;

	// Free buffer
	if(pFreeNodeFxn != NULL)
	{
		pthread_mutex_lock(&(hMbx->lock));
		for(i=0; i<hMbx->cnt; i++)
		{
			hNode = hMbx->buf[hMbx->rpos];
			pFreeNodeFxn(hNode);
			hMbx->rpos = (hMbx->rpos + 1) % hMbx->number;
		}
		pthread_mutex_unlock(&(hMbx->lock));
	}

	pthread_mutex_destroy(&(hMbx->lock));
	pthread_cond_destroy(&(hMbx->cond));

	free(hMbx);
}


/*
 *
 */
int MBX_post(MBX_Handle hMbx, void *value, int sz)
{
	int ret = MBX_OK;

	pthread_mutex_lock(&(hMbx->lock));

	if(hMbx->bFlush)
	{
		pthread_mutex_unlock(&(hMbx->lock));
		return MBX_FLUSH;
	}

	if(hMbx->cnt != hMbx->number)
	{
		hMbx->buf[hMbx->wpos] = value;
		hMbx->wpos = (hMbx->wpos + 1) % hMbx->number;

		if(hMbx->cnt == 0)
		{
			pthread_cond_signal(&(hMbx->cond));
		}
		hMbx->cnt++;
	}
	else
	{
		ret = MBX_FULL;
	}
	pthread_mutex_unlock(&(hMbx->lock));

	return ret;
}


/*
 *
 */
int MBX_getActiveEntity(MBX_Handle hMbx)
{
#if 0	// Howard modified this code
	if(hMbx->wpos >= hMbx->rpos)
		return hMbx->wpos - hMbx->rpos;
	else
		return hMbx->wpos + hMbx->number - hMbx->rpos;
#else
	return hMbx->cnt;
#endif
}


/*
 *
 */
void MBX_flush(MBX_Handle hMbx)
{
	pthread_mutex_lock(&(hMbx->lock));

	hMbx->bFlush = 1;
	if(hMbx->cnt == 0)
	{
		pthread_cond_signal(&(hMbx->cond));
	}

	pthread_mutex_unlock(&(hMbx->lock));
}


/*
 *
 */
int MBX_pend(MBX_Handle hMbx, void **value)
{
	pthread_mutex_lock(&(hMbx->lock));

	if(hMbx->bFlush)
	{
		pthread_mutex_unlock(&(hMbx->lock));
		return MBX_FLUSH;
	}

	if(hMbx->cnt == 0)
	{
		pthread_cond_wait(&(hMbx->cond), &(hMbx->lock));
	}

	hMbx->cnt--;
	*value = hMbx->buf[hMbx->rpos];
	hMbx->rpos = (hMbx->rpos + 1) % hMbx->number;

	pthread_mutex_unlock(&(hMbx->lock));

	return MBX_OK;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */
