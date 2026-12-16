//**********************************************************************************
//
//                              Camera Program
//
//      Copyright (c) 2014 - 2026 AVAL DATA Corporation All Right Reserved.
//
// The distribution policy is described in the file "COPYING"
// furnished with this package.
//
// ipu.c - FFC/DPC Initialize Program
//**********************************************************************************

//----------------------------------------------------------------------------------
// includes
//----------------------------------------------------------------------------------
#include "../Common/common.h"


//----------------------------------------------------------------------------------
// externs
//----------------------------------------------------------------------------------
extern int gFfcStatus;								// FFC Status


//**********************************************************************************
//	FFC初期化
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		-
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int ipuFfcInitialize (void)
{
	int status;
	unsigned int adrs;
	unsigned int ffcEnable, ffcMemAdrs, ffcSize, ffcFlash;
	unsigned int ffcNum;
	unsigned int data32;
	int ffcCorMode;

//@@@1
	unsigned char *ptr8;
	unsigned char data8[3];
	unsigned int ix,x,y;
	int wMax = sensorWidth();
	int hMax = sensorHeight();
//@@@1
	

	//------------------------------------------------------------
	// FFCメモリ領域クリア
	//------------------------------------------------------------
	DEBUG_PRINT_FORCE("FFC Mem Set Start\n");	//@@@1
	//@@@1memset ((void *)FFC_MEMORY_ADRS, 0, FFC_ALL_SIZE_FIRST);

//@@@1
	data8[0] = 0x00;
	data8[1] = 0x10;
	data8[2] = 0x00;
	for (y=0; y<hMax; y++)
	{
		ptr8 = (unsigned char *)(FFC_MEMORY_ADRS + y * FFC_WIDTH_DATA_ALIGH);
		for (x=0; x<wMax; x++)
		{
			for (ix=0; ix<3; ix++, ptr8++)
				*ptr8 = data8[ix];
		}
	}
		
	
	DEBUG_PRINT_FORCE("FFC Mem Set End\n");	//@@@1

	//OUT32 (0x6c002008, FFC_MEMORY_ADRS);	//@@@1
	//OUT32 (0x6c00200c, 0x1010000);	//@@@1 2592*2056
//@@@1
	//------------------------------------------------------------
	// FFC補正モード初期化
	//------------------------------------------------------------
	cameraParamUserReadMem (CAMERA_SAVE_USER_NUM, CAMERA_SAVE_FFC_COR_MODE_ADRS, &adrs, &data32);
	OUT32 (FIRM_DATA_FFC_CORECTION_MODE_ADRS, data32);
	ffcCorMode = data32;

	//------------------------------------------------------------
	// FFC Disable
	//------------------------------------------------------------
	OUT32 (FPGA_FFC_CTRL_ADRS, 0);

	//------------------------------------------------------------
	// FFC Enable取得
	//------------------------------------------------------------
	adrs = 0;
	ffcEnable = 0;
	cameraParamUserReadMem (CAMERA_SAVE_USER_NUM, CAMERA_SAVE_FFC_ENABLE_ADRS, &adrs, &ffcEnable);
	if ((adrs == 0) && (ffcEnable == 0))
		ffcEnable = (FPGA_FFC_CTRL_GAIN_ENABLE_BIT | FPGA_FFC_CTRL_OFFSET_ENABLE_BIT | FPGA_FFC_CTRL_ENABLE_BIT);	// Offset/Gain有効

	//------------------------------------------------------------
	// FFCアドレス取得
	//------------------------------------------------------------
	ffcMemAdrs = FFC_MEMORY_ADRS;

	//------------------------------------------------------------
	// FFC Size取得
	//------------------------------------------------------------
	adrs = 0;
	ffcSize = 0;
	cameraParamUserReadMem (CAMERA_SAVE_USER_NUM, CAMERA_SAVE_FFC_SIZE_ADRS, &adrs, &ffcSize);
	if ((adrs == 0) && (ffcSize == 0))
		ffcSize = CAMERA_HEIGHT_MAX * FFC_WIDTH_DATA_ALIGH;

	//------------------------------------------------------------
	// FFC番号取得
	//------------------------------------------------------------
	adrs = 0;
	ffcNum = 0;
	ffcGetLoadNum ((int *)&ffcNum);

	// Error Clear
	gFfcStatus = 0;

	//--------------------------------------------------------------------------------
	// 1次補正 FFCパラメータ初期化 & Enable
	//--------------------------------------------------------------------------------
	if (ffcCorMode == FFC_CORRECTION_MODE_FIRST)
	{
#if defined (MODE_FFC_SHADING_LINE)
_FIRST_MODE:
#endif
		// FFC補正モード
		if ((status = ffcSetCorMode (FFC_CORRECTION_MODE_FIRST)) != AVAL_STATUS_SUCCESS)
			goto _DONE;

		// FFC Flashアドレス取得
		if ((status = ffcGetFlashAdrs (ffcNum, &ffcFlash)) != AVAL_STATUS_SUCCESS)
			ffcFlash = FLASH_FFC0_ADRS;

		// メモリへ保存
		cameraParamUserWriteMem (CAMERA_SAVE_USER_NUM, CAMERA_SAVE_FFC_FLASH_ADRS, 0, ffcFlash);

		// 通常機能有効
		if ((status = ffcInitialize (ffcFlash, ffcMemAdrs, ffcSize, ffcEnable)) != AVAL_STATUS_SUCCESS)
			goto _DONE;
	}	
	//--------------------------------------------------------------------------------
	// Shading Line補正 FFCパラメータ初期化 & Enable
	//--------------------------------------------------------------------------------
#if defined (MODE_FFC_SHADING_LINE)
	else if (ffcCorMode == FFC_CORRECTION_MODE_SHADING_LINE)
	{
		// FFC補正モード
		if ((status = ffcSetCorMode (ffcCorMode)) != AVAL_STATUS_SUCCESS)
			goto _DONE;
		
		// FFC Flashアドレス取得
		if ((status = ffcGetFlashAdrsShadingLine (ffcNum, &ffcFlash)) != AVAL_STATUS_SUCCESS)
			ffcFlash = FLASH_FFC0_ADRS;

		// メモリへ保存
		cameraParamUserWriteMem (CAMERA_SAVE_USER_NUM, CAMERA_SAVE_FFC_FLASH_ADRS, 0, ffcFlash);

		// 通常機能有効
		if ((status = ffcInitializeShadingLine (ffcFlash, ffcMemAdrs, ffcEnable)) != AVAL_STATUS_SUCCESS)
		{
			if (status == MAKE_ERROR_STATUS (AVAL_STATUS_FFC, AVAL_STATUS_INVALID_VALUE))
			{
				goto _FIRST_MODE;
			}
		}
	}
#endif // #if defined (MODE_FFC_SHADING_LINE)

_DONE:
//@@@1
	//OUT32 (FPGA_FFC_CTRL_ADRS,0);
	//OUT32 (0x6c002008, FFC_MEMORY_ADRS);	//@@@1
	//OUT32 (0x6c00200c, 0x1010000);	//@@@1 2592*2056
//@@@1
	
	return (status);
}


//**********************************************************************************
//	DPC初期化
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		-
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int ipuDpcInitialize (void)
{
	int status;
	unsigned int adrs;
	unsigned int dpcEnable, dpcMemAdrs, dpcSize;
	unsigned int dpcFlash;
	unsigned int dpcNum;

	//------------------------------------------------------------
	// DPCメモリ領域クリア
	//------------------------------------------------------------
#if defined (MODE_DPC_DATA_ALIGN_ADJUST)
	// DPCは別の場所で実施
	//memset ((void *)DPC_MEMORY_ADRS, 0, DPC_ALL_SIZE);
#endif // #if defined (MODE_DPC_DATA_ALIGN_ADJUST)

	//------------------------------------------------------------
	// DPC補正モード初期化
	//------------------------------------------------------------
	OUT32 (FIRM_DATA_DPC_ADJUST_MODE_ADRS, 0);

	//------------------------------------------------------------
	// DPC Disable
	//------------------------------------------------------------
	dpcSetEnableMode (MODE_DISABLE);

	//------------------------------------------------------------
	// DPCクリア
	//------------------------------------------------------------
	dpcClearBatchCount ();

	//------------------------------------------------------------
	// DPC Enable取得
	//------------------------------------------------------------
	adrs = 0;
	dpcEnable = 0;
	cameraParamUserReadMem (CAMERA_SAVE_USER_NUM, CAMERA_SAVE_DPC_ENABLE_ADRS, &adrs, &dpcEnable);
	if ((adrs == 0) && (dpcEnable == 0))
		dpcEnable = FPGA_DPC_CTRL_ENABLE_BIT;

	//------------------------------------------------------------
	// DPCアドレス取得
	//------------------------------------------------------------
	dpcMemAdrs = DPC_MEMORY_ADRS;

	//------------------------------------------------------------
	// DPCサイズ取得
	//------------------------------------------------------------
	adrs = 0;
	dpcSize = 0;
	cameraParamUserReadMem (CAMERA_SAVE_USER_NUM, CAMERA_SAVE_DPC_MEM_SIZE, &adrs, &dpcSize);
	if ((adrs == 0) && (dpcSize == 0))
		dpcSize = 0;

	//------------------------------------------------------------
	// DPC番号取得
	//------------------------------------------------------------
	adrs = 0;
	dpcNum = 0;
	dpcGetLoadNum ((int *)&dpcNum);

	// メモリへ保存
	dpcSetLoadNum (dpcNum);
	
	//------------------------------------------------------------
	// DPC Flashアドレス取得
	//------------------------------------------------------------
	if ((status = dpcGetFlashAdrs (dpcNum, &dpcFlash)) != AVAL_STATUS_SUCCESS)
		dpcFlash = FLASH_DPC_ADRS;

	// メモリへ保存
	cameraParamUserWriteMem (CAMERA_SAVE_USER_NUM, CAMERA_SAVE_DPC_FLASH_ADRS, 0, dpcFlash);

	//------------------------------------------------------------
	// DPCパラメータ初期化 & Enable
	//------------------------------------------------------------

	// DPC調整モード初期化
	OUT32 (FIRM_DATA_DPC_ADJUST_MODE_ADRS, DPC_ADJUST_MODE_DEFAULT);

	// DPC初期化
	if ((status = dpcInitialize (dpcFlash, dpcMemAdrs, dpcSize, dpcEnable)) != AVAL_STATUS_SUCCESS)
		goto _DONE;

	//------------------------------------------------------------
	// 欠陥画素最大補正数設定
	//------------------------------------------------------------
	OUT32 (FIRM_DATA_DPC_MAX_NUM_COUNT_ADRS, NUM_DEFECTION_PIX);

	//------------------------------------------------------------
	// ステータス設定(DPC固有)
	//------------------------------------------------------------
	OUT32 (FIRM_DATA_DPC_STATUS_ADRS, 0);

_DONE:
	return (status);
}


// eof
