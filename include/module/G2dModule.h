/*
 * G2dModule.h
 *
 *  Created on: 2024年12月27日
 *      Author: 86150
 */

#ifndef INCLUDE_MODULE_G2DMODULE_H_
#define INCLUDE_MODULE_G2DMODULE_H_

#include "Global.h"
#include "g2d_driver_enh.h"
#include "ion_head.h"


#define MAX_G2D_NUM  (2)

typedef enum _tagG2D_CTRL_TypeObj{
	G2D_CTRL_USB_CAMERA = 0,
	G2D_CTRL_DVP_CAMERA = 1,
	G2D_CTRL_TOTAL
}eG2D_CTRL_TYPE;

typedef struct _tagG2dCtrlObj{

	int             g2d_fd;
	int             ion_fd;
	int             is_lbc;
	g2d_lbc_rot     info;
	struct ion_info src_ion;
	struct ion_info dst_ion;

	uint32_t 	 	in_size;
	uint32_t     	out_size;

}G2dCtrlObj, *G2dCtrlHandle;


/*
 *
 */
G2dCtrlHandle G2dCtrlCreate();


/*
 *
 */
void G2dCtrlDestroy(G2dCtrlHandle hG2dCtrl);


/*
 *
 */
int G2dCtrlInit(G2dCtrlHandle hG2dCtrl, G2dModeSettingHandle hG2dModeSetting);


/*
 *
 */
int G2dCtrlDeinit(G2dCtrlHandle hG2dCtrl);


/*
 *
 */
int G2dCtrlUpdateSrc(G2dCtrlHandle hG2dCtrl, uint8_t *data, uint32_t size);


/*
 *
 */
int G2dCtrlBlt(G2dCtrlHandle hG2dCtrl);


/*
 *
 */
void G2dCleanUp(G2dCtrlHandle hG2dCtrl);



#endif /* INCLUDE_MODULE_G2DMODULE_H_ */
