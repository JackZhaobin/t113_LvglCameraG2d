/*
 * Mbx.h
 *
 *  Created on: 2025年1月12日
 *      Author: 86150
 */

#ifndef INCLUDE_MISC_MBX_H_
#define INCLUDE_MISC_MBX_H_


#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

#include <pthread.h>

enum {
	MBX_FULL = 2,
	MBX_FLUSH = 1,
	MBX_OK = 0,
	MBX_FAIL = -1
};

#define MBXBUF_MAXNUM	20

/*
 *
 */
typedef struct _tagSUB_MBX
{
	unsigned char	*buf;
	unsigned int	size;
}SUB_MBX_Obj, *SUB_MBX_Handle;


/*
 *
 */
typedef struct _tagMBX
{
	pthread_mutex_t lock;
	pthread_cond_t	cond;

	void			*buf[MBXBUF_MAXNUM];
	int				wpos;
	int				rpos;
	int				cnt;
	int				number;
	int				bFlush;
}MBX_Obj, *MBX_Handle;


typedef void(*HzhyFreeNodeFxnType)(void *);


/*
 *
 */
MBX_Handle	MBX_create(int number);
void 		MBX_reset(MBX_Handle hMbx, HzhyFreeNodeFxnType pFreeNodeFxn);
void 		MBX_delete(MBX_Handle hMbx, HzhyFreeNodeFxnType pFreeNodeFxn);
int 		MBX_post(MBX_Handle hMbx, void *value, int sz);
void 		MBX_flush(MBX_Handle hMbx);
int 		MBX_pend(MBX_Handle hMbx, void **value);
int 		MBX_getActiveEntity(MBX_Handle hMbx);


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* INCLUDE_MISC_MBX_H_ */
