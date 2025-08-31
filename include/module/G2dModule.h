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
	G2D_CTRL_G2D_BLT = 2,
	G2D_CTRL_G2D_TCON = 3,
	G2D_CTRL_TOTAL
}eG2D_CTRL_CAMERA_TYPE;


typedef struct _tagG2dFeatureObj{

	int             is_lbc;
	g2d_lbc_rot     info;
	struct ion_info src_ion;
	struct ion_info dst_ion;

	uint32_t 	 	in_size;
	uint32_t     	out_size;

	bool            usedFlag;

}G2dFeatureObj, *G2dFeatureHandle;



typedef struct _tagG2dBldObj{

	g2d_bld         info;
	struct ion_info dst_ion;

	uint32_t     	out_size;

	
}G2dBldObj, *G2dBldHandle;


typedef struct _tagG2dTconObj{

	G2dFeatureObj mG2dFeature;
	
}G2dTconObj, *G2dTconHandle;



typedef struct _tagG2dCtrlObj{

	int             g2d_fd;
	int             ion_fd;
	G2dFeatureObj   mG2dFeature[G2D_CTRL_G2D_BLT];
	
	G2dBldObj       mG2dBld;

	G2dTconObj      mG2dTcon;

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
int G2dCtrlInit(G2dFeatureHandle hG2dFeature, G2dModeSettingHandle hG2dModeSetting);


/*
 *
 */
int G2dFeatureDeinit(G2dFeatureHandle hG2dFeature);


/*
 *
 */
int G2dCtrlDeinit(G2dCtrlHandle hG2dCtrl);




/*
 *
 */
int G2dCtrlBlt(G2dCtrlHandle hG2dCtrl, eG2D_CTRL_CAMERA_TYPE  g2d_camera_type);


/*
 *
 */
int G2dBltInit(G2dBldHandle hG2dBld, G2dBldSettingHandle hG2dBldSetting);


/*
 * 
 */
int G2dTconInit(G2dFeatureHandle hG2dFeature, G2dModeSettingHandle hG2dModeSetting);



/*
 *
 */
void G2dCleanUp(G2dCtrlHandle hG2dCtrl);



#endif /* INCLUDE_MODULE_G2DMODULE_H_ */
