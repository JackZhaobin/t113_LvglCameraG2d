/*
 * Global.h
 *
 *  Created on: 2024年12月22日
 *      Author: 86150
 */

#ifndef INCLUDE_GLOBAL_H_
#define INCLUDE_GLOBAL_H_

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/mman.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <semaphore.h>


#include <sys/types.h>
#include <sys/socket.h>
#include "zlog.h"
#include "Gadget.h"
#include "cJSON.h"
#include "parseJsonParam.h"

#define TRUE   1
#define FALSE  0

#define SAFT_FREE(x) {if(x != NULL) {free(x); x=NULL;}}


/*
 *
 */
#define ALIGN_16B(x) (((x) + (15)) & ~(15))
#define ALIGN_32B(x) (((x) + (31)) & ~(31))
#define ALIGN_4K(x) (((x) + (4095)) & ~(4095))

#endif /* INCLUDE_GLOBAL_H_ */
