/*
 * parseJsonParam.c
 *
 *  Created on: 2024年12月27日
 *      Author: 86150
 */

#ifndef SRC_MSIC_PARSEJSONPARAM_C_
#define SRC_MSIC_PARSEJSONPARAM_C_

#include "parseJsonParam.h"
#include "Global.h"


/*
 *
 */
G2dParamHandle JsonG2dParamCreate()
{
	G2dParamHandle hG2dParam = NULL;

	hG2dParam = (G2dParamHandle)malloc(sizeof(G2dParamObj));
	if(hG2dParam ==NULL)
	{
		dzlog_error( "Failure to create hG2dParam");
	}
	memset(hG2dParam, 0, sizeof(G2dParamObj));

	return hG2dParam;

}

/*
 *
 */
cJSON * GetJsonCfgFile(const char *filename)
{
	unsigned int  	len = 0;
	char 			*data = NULL;
	FILE 			*fp;
	cJSON 			*hJson = NULL;

	printf("config file name is %s\n", filename);
	// Open and read configure file
	fp = fopen(filename, "r+");
	if (NULL == fp)
	{
		dzlog_info("file not exist.\n");
		return NULL;
	}

	fseek(fp, 0, SEEK_END);      /*set  end of file*/
	len = ftell(fp);             /*get the file len*/
	fseek(fp, 0, SEEK_SET);      /*set the begin of the file*/
	data = (char*) malloc(len + 1);
	fread(data, 1, len, fp);     /*fread to fp*/
	fclose(fp);

	// Parse the input byte buffer
	hJson = cJSON_Parse(data);
	if (!hJson)
	{
		dzlog_info("Error before: [%s]\n", cJSON_GetErrorPtr());
		return NULL;
	}

	// Free the allocated buffer
	if (data != NULL)
		free(data);

	return hJson;
}


int cJSONGetObjectItemToUint16(cJSON *array_item, char *string, uint16_t *value)
{
	int   ret = 0;
	cJSON *sub_item;

	sub_item = cJSON_GetObjectItem(array_item, string);
	if(sub_item != NULL)
	{
		 *value = (uint16_t)sub_item->valueint;
	}
	else
	{
		ret =  -1;
		dzlog_error("%s json parse err!", string);
	}


	return ret;
}

int GetG2dCfgInfViaJson(cJSON *hJson, G2dParamHandle hG2dParam)
{
	int    ret = 0, num = 0;
	cJSON *item, *array_item, *sub_item;

	if ((hJson == NULL) || (hG2dParam == NULL))
	{
		return -1;
	}
	item = cJSON_GetObjectItem(hJson, "para_list");
	if(item == NULL)
		return -2;

	num = cJSON_GetArraySize(item);
	if(num >= MAX_G2D_PARSE_NUM)
		num = MAX_G2D_PARSE_NUM;

	hG2dParam->num = num;

	for(int i = 0; i < num; i++)
	{

		array_item = cJSON_GetArrayItem(item, i);

		cJSONGetObjectItemToUint16(array_item, "flag_h",  &hG2dParam->mG2dModeSetting[i].flag_h);
		cJSONGetObjectItemToUint16(array_item, "is_lbc",  &hG2dParam->mG2dModeSetting[i].is_lbc);
		cJSONGetObjectItemToUint16(array_item, "src_image_h.format",  &hG2dParam->mG2dModeSetting[i].src_image_h_format);
		cJSONGetObjectItemToUint16(array_item, "src_image_h.width",   &hG2dParam->mG2dModeSetting[i].src_image_h_width);
		cJSONGetObjectItemToUint16(array_item, "src_image_h.height",  &hG2dParam->mG2dModeSetting[i].src_image_h_height);

		cJSONGetObjectItemToUint16(array_item, "src_image_h.clip_rect.x",  &hG2dParam->mG2dModeSetting[i].src_image_h_clip_rect_x);
		cJSONGetObjectItemToUint16(array_item, "src_image_h.clip_rect.y",  &hG2dParam->mG2dModeSetting[i].src_image_h_clip_rect_y);
		cJSONGetObjectItemToUint16(array_item, "src_image_h.clip_rect.w",  &hG2dParam->mG2dModeSetting[i].src_image_h_clip_rect_w);
		cJSONGetObjectItemToUint16(array_item, "src_image_h.clip_rect.h",  &hG2dParam->mG2dModeSetting[i].src_image_h_clip_rect_h);

		cJSONGetObjectItemToUint16(array_item, "dst_image_h.format",  &hG2dParam->mG2dModeSetting[i].dst_image_h_format);
		cJSONGetObjectItemToUint16(array_item, "dst_image_h.width",   &hG2dParam->mG2dModeSetting[i].dst_image_h_width);
		cJSONGetObjectItemToUint16(array_item, "dst_image_h.height",  &hG2dParam->mG2dModeSetting[i].dst_image_h_height);

		cJSONGetObjectItemToUint16(array_item, "dst_image_h.clip_rect.x",  &hG2dParam->mG2dModeSetting[i].dst_image_h_clip_rect_x);
		cJSONGetObjectItemToUint16(array_item, "dst_image_h.clip_rect.y",  &hG2dParam->mG2dModeSetting[i].dst_image_h_clip_rect_y);
		cJSONGetObjectItemToUint16(array_item, "dst_image_h.clip_rect.w",  &hG2dParam->mG2dModeSetting[i].dst_image_h_clip_rect_w);
		cJSONGetObjectItemToUint16(array_item, "dst_image_h.clip_rect.h",  &hG2dParam->mG2dModeSetting[i].dst_image_h_clip_rect_h);

		dzlog_info("====>mG2dModeSetting[%d]: ", i);
		dzlog_info("flag_h = %d, is_lbc = %d", hG2dParam->mG2dModeSetting[i].flag_h, hG2dParam->mG2dModeSetting[i].is_lbc);
		dzlog_info("src_image_h.format = %d, src_image_h.width = %d, src_image_h.height = %d", hG2dParam->mG2dModeSetting[i].src_image_h_format, hG2dParam->mG2dModeSetting[i].src_image_h_width, hG2dParam->mG2dModeSetting[i].src_image_h_height);
		dzlog_info("src_image_h.clip_rect.x = %d, src_image_h.clip_rect.y = %d, src_image_h.clip_rect.w = %d, src_image_h.clip_rect.h = %d", hG2dParam->mG2dModeSetting[i].src_image_h_clip_rect_x, hG2dParam->mG2dModeSetting[i].src_image_h_clip_rect_y, hG2dParam->mG2dModeSetting[i].src_image_h_clip_rect_w, hG2dParam->mG2dModeSetting[i].src_image_h_clip_rect_h);

		dzlog_info("dst_image_h.format = %d, dst_image_h.width = %d, dst_image_h.height = %d", hG2dParam->mG2dModeSetting[i].dst_image_h_format, hG2dParam->mG2dModeSetting[i].dst_image_h_width, hG2dParam->mG2dModeSetting[i].dst_image_h_height);
		dzlog_info("dst_image_h.clip_rect.x = %d, dst_image_h.clip_rect.y = %d, dst_image_h.clip_rect.w = %d, dst_image_h.clip_rect.h = %d", hG2dParam->mG2dModeSetting[i].dst_image_h_clip_rect_x, hG2dParam->mG2dModeSetting[i].dst_image_h_clip_rect_y, hG2dParam->mG2dModeSetting[i].dst_image_h_clip_rect_w, hG2dParam->mG2dModeSetting[i].dst_image_h_clip_rect_h);
	}

	return ret;
}


/*
 * Get hG2dParam from g2d_param.json
 */
cJSON *GetG2dConfigParam(G2dParamHandle hG2dParam)
{
	cJSON 	 *hJson, *item;

	if(hG2dParam == NULL)
	{
		dzlog_error("hG2dParam is NULL, error!");
		return NULL;
	}

	hJson = GetJsonCfgFile(JSON_G2D_FILE_NAME);
	if(hJson == NULL)
	{
		dzlog_error("hJson is NULL, error!");
		return NULL;
	}

	/**/
	GetG2dCfgInfViaJson(hJson, hG2dParam);


	return hJson;
}




#endif /* SRC_MSIC_PARSEJSONPARAM_C_ */
