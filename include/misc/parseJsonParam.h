/*
 * parseJsonParam.h
 *
 *  Created on: 2024年12月27日
 *      Author: 86150
 */

#ifndef INCLUDE_MISC_PARSEJSONPARAM_H_
#define INCLUDE_MISC_PARSEJSONPARAM_H_


#include"Global.h"

#define JSON_G2D_FILE_NAME  "g2d_param.json"

typedef struct _tagG2dModeSettingObj{

	uint16_t  flag_h;
	uint16_t  is_lbc;

	uint16_t  src_image_h_format;
	uint16_t  src_image_h_width;
	uint16_t  src_image_h_height;
	uint16_t  src_image_h_clip_rect_x;
	uint16_t  src_image_h_clip_rect_y;
	uint16_t  src_image_h_clip_rect_w;
	uint16_t  src_image_h_clip_rect_h;

	uint16_t  dst_image_h_format;
	uint16_t  dst_image_h_width;
	uint16_t  dst_image_h_height;
	uint16_t  dst_image_h_clip_rect_x;
	uint16_t  dst_image_h_clip_rect_y;
	uint16_t  dst_image_h_clip_rect_w;
	uint16_t  dst_image_h_clip_rect_h;

}G2dModeSettingObj, *G2dModeSettingHandle;


typedef enum _tagG2D_JSON_TypeObj{
	G2D_JSON_USB_CAMERA = 0,
	G2D_JSON_DVP_CAMERA = 1,
	G2D_JSON_TOTAL
}eG2D_JSON_TYPE;






typedef struct _tagG2dBldSettingObj{

	uint16_t    bld_cmd;

	uint16_t    src_image_0_format;	
	uint16_t    src_image_0_width;	
	uint16_t	src_image_0_height;
	uint16_t    src_image_0_clip_rect_x;
	uint16_t	src_image_0_clip_rect_y;
	uint16_t	src_image_0_clip_rect_w;
	uint16_t	src_image_0_clip_rect_h;
	uint16_t	src_image_0_coor_x;
	uint16_t	src_image_0_coor_y;

	uint16_t	src_image_1_format;
	uint16_t	src_image_1_width;
	uint16_t	src_image_1_height;
	uint16_t	src_image_1_clip_rect_x;
	uint16_t	src_image_1_clip_rect_y;
	uint16_t	src_image_1_clip_rect_w;
	uint16_t	src_image_1_clip_rect_h;
	uint16_t	src_image_1_coor_x;
	uint16_t	src_image_1_coor_y;
	uint16_t	dst_image_format;
	uint16_t	dst_image_width;
	uint16_t	dst_image_height;
	uint16_t	dst_image_clip_rect_x;
	uint16_t	dst_image_clip_rect_y;
	uint16_t	dst_image_clip_rect_w;
	uint16_t	dst_image_clip_rect_h;
	uint16_t	src_image_0_alpha;

	

}G2dBldSettingObj, *G2dBldSettingHandle;



typedef struct _tagEncoderTconSettingObj{
	uint16_t  encode_format;
	uint16_t  src_format;
	uint16_t  src_width;
	uint16_t  src_height;
	uint16_t  dst_width;
	uint16_t  dst_height;


}EncoderTconSettingObj, *EncoderTconSettingHandle;


/*
 *
 */
typedef struct _tagG2dParamObj
{

	uint16_t            num;
	G2dModeSettingObj   mG2dModeSetting[G2D_JSON_TOTAL];

	G2dBldSettingObj    mG2dBldSetting;

	G2dModeSettingObj   mG2dTconSetting;

	EncoderTconSettingObj mEncoderTconSetting;

}G2dParamObj, *G2dParamHandle;



/*
 *
 */
G2dParamHandle JsonG2dParamCreate();


/*
 *
 */
cJSON *GetG2dConfigParam(G2dParamHandle hG2dParam);



#endif /* INCLUDE_MISC_PARSEJSONPARAM_H_ */
