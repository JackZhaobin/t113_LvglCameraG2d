/*
 * Gadget.h
 *
 *  Created on: 2025年1月1日
 *      Author: 86150
 */

#ifndef INCLUDE_MISC_GADGET_H_
#define INCLUDE_MISC_GADGET_H_

#include <Global.h>


/*
 *
 */
uint64_t HzhyGetNowUs();


/*
 *
 */
void HzhyShowCurrentDate();

/*
 *
 */
void *HzhyMalloc(uint32_t len);


/*
 *
 */
void DumpAddrLen(unsigned char *addr,unsigned int byte);


/*
 *
 */
void HzhyGadgetPopen(char *cmd, char *value, uint16_t len);


/*
 *
 */
int createFile(const char* fileName);


/*
 *
 */
int writeFile(const char* fileName, void* _buf, uint32_t _bufLen);


/*
 *
 */
int file_exists(char *filename);

#endif /* INCLUDE_MISC_GADGET_H_ */
