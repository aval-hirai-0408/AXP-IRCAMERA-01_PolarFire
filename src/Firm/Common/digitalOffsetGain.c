//**********************************************************************************
//
//                              Camera Program
//
//      Copyright (c) 2014 - 2026 AVAL DATA Corporation All Right Reserved.
//
// The distribution policy is described in the file "COPYING"
// furnished with this package.
//
// digitalOffsetGain.c - Digital Offset Gain Program
//**********************************************************************************

//----------------------------------------------------------------------------------
// includes
//----------------------------------------------------------------------------------
#include "../Common/common.h"


//----------------------------------------------------------------------------------
// globals
//----------------------------------------------------------------------------------

// Digital Offset Gain Status
int gDogStatus = 0;


//**********************************************************************************
// Digital Offset Gain初期化
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		-
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int dogInitialize (void)
{
	int status = AVAL_STATUS_SUCCESS;

	cameraLogMsg (MSG_LEVEL_INFO, __FILE__, __func__, __LINE__, status, "Digital Offset Gain Initialize\n");
	
	// Register Data Restore
	if ((status = cameraParamWriteRegister (CAMERA_SAVE_USER_NUM, CAMERA_SAVE_OG_ADRS, CAMERA_SAVE_OG_SIZE)) != AVAL_STATUS_SUCCESS)
	{
		gDogStatus = status;
		goto _DONE;
	}

_DONE:
	return (status);
}


//**********************************************************************************
// Digital Offset Max/Min取得
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		pOffset2Min			：Offset2最小値を格納するポインタ
//		pOffset2Max			：Offset2最大値を格納するポインタ
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int dogGetOffset2MaxMin (int *pOffset2Min, int *pOffset2Max)
{
	int status = AVAL_STATUS_SUCCESS;
	int bit;

	// Check pOffset2Min Parameter
	if (pOffset2Min == NULL)
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_CAMERA, AVAL_STATUS_INVALID_PARAMETER);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, "Digital Offset Max/Min pOffset2Min NULL Parameter Error.\n");
		goto _DONE;
	}

	// Check pOffset2Max Parameter
	if (pOffset2Max == NULL)
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_CAMERA, AVAL_STATUS_INVALID_PARAMETER);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, "Digital Offset Max/Min pOffset2Max NULL Parameter Error.\n");
		goto _DONE;
	}

	// Bit数取得
	if ((status = aoiGetBitWidth (&bit)) != AVAL_STATUS_SUCCESS)
		goto _DONE;

	// Offset Max/Min
	if (bit == 8)
	{
		*pOffset2Min = DOG_OFFSET2_8BIT_MIN;
		*pOffset2Max = DOG_OFFSET2_8BIT_MAX;
	}
	else if (bit == 10)
	{
		*pOffset2Min = DOG_OFFSET2_10BIT_MIN;
		*pOffset2Max = DOG_OFFSET2_10BIT_MAX;
	}
	else if (bit == 12)
	{
		*pOffset2Min = DOG_OFFSET2_12BIT_MIN;
		*pOffset2Max = DOG_OFFSET2_12BIT_MAX;
	}
	else if (bit == 14)
	{
		*pOffset2Min = DOG_OFFSET2_14BIT_MIN;
		*pOffset2Max = DOG_OFFSET2_14BIT_MAX;
	}
	else
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_CAMERA, AVAL_STATUS_INVALID_PARAMETER);
		sprintf (gLogMsgBuff, "Digital Offset Bit(%d) Parameter Error.\n", bit);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, gLogMsgBuff);
		goto _DONE;
	}

_DONE:
	return (status);
}


//**********************************************************************************
// Gain設定
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		gain				：ゲイン
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int digitalSetGain (float gain)
{
	int status = AVAL_STATUS_SUCCESS;
	int data;
	double magnification;

	// Check gain Parameter
	if ((gain < DOG_DECIBEL_MIN) || (gain > DOG_DECIBEL_MAX))
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_CAMERA, AVAL_STATUS_INVALID_PARAMETER);
		sprintf (gLogMsgBuff, "Digital Gain(%.2f) Parameter Error. (Min:%.2f / Max:%.2f)\n", gain, DOG_DECIBEL_MIN, DOG_DECIBEL_MAX);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, gLogMsgBuff);
		goto _DONE;
	}

	// DB=>倍率
	magnification = pow(10, gain/20);

	// Digital Gain設定 (double値をレジスタ設定値に変換)
	data = DOG_GAIN_VALUE_TO_REG(magnification);

	if (data > FPGA_DOG_GAIN_MASK)
		data = FPGA_DOG_GAIN_MASK;

	// 負数?
	if (gain < 0)
		data |= FPGA_DOG_GAIN_CODE;

	OUT32 (FPGA_DOG_GAIN_ADRS, (data & FPGA_DOG_GAIN_MASK));

_DONE:
	return (status);
}


//**********************************************************************************
// Digital Gain取得
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		pGain				：ゲインを格納するポインタ
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int digitalGetGain (float *pGain)
{
	int status = AVAL_STATUS_SUCCESS;
	int data;
	double magnification;
	float dbData;
	int flag = 0;
	
	// Check pGain Parameter
	if (pGain == NULL)
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_CAMERA, AVAL_STATUS_INVALID_PARAMETER);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, "Digital Gain NULL Parameter Error.\n");
		goto _DONE;
	}

	// Digital Gain取得
	data = IN32 (FPGA_DOG_GAIN_ADRS) & FPGA_DOG_GAIN_MASK;
	if (data & FPGA_DOG_GAIN_CODE)
	{
		flag = 1;
		data &= ~FPGA_DOG_GAIN_CODE;
	}

	 // 倍率データ取得
	 magnification = (double)DOG_GAIN_REG_TO_VALUE (data);

	 // 倍率 => Decibel変換
	 dbData = 20 * log10(magnification);

	// 負数?
	if (flag == 1)
		dbData = 0 - dbData;
	
	*pGain = dbData;

_DONE:
	return (status);
}


//**********************************************************************************
// Gain設定(倍率)
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		gain				：ゲイン
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int digitalSetGainX (float gain)
{
	int status = AVAL_STATUS_SUCCESS;
	int data;
	double gainDouble;

	gain += 0.005; //四捨五入

	// 小数点第2位まで有効
	data = gain * DIGITAL_GAIN_VALID_POINT;
	gainDouble = (double)((double)data / (double)DIGITAL_GAIN_VALID_POINT);

	// Check gain Parameter
	if ((gainDouble < DOG_GAIN_MIN) || (gainDouble > DOG_GAIN_MAX))
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_CAMERA, AVAL_STATUS_INVALID_PARAMETER);
		sprintf (gLogMsgBuff, "Digital Gain(%.2f) Parameter Error. (Min:%.2f / Max:%.2f)\n", gainDouble, DOG_GAIN_MIN, DOG_GAIN_MAX);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, gLogMsgBuff);
		goto _DONE;
	}

	// Digital Gain設定 (double値をレジスタ設定値に変換)
	data = DOG_GAIN_VALUE_TO_REG(gainDouble);

	// 負数?
	//if (gain < 0)
		//data |= FPGA_DOG_GAIN_CODE;

	OUT32 (FPGA_DOG_GAIN_ADRS, (data & FPGA_DOG_GAIN_MASK));

_DONE:
	return (status);
}


//**********************************************************************************
// Digital Gain取得(倍率)
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		pGain				：ゲインを格納するポインタ
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int digitalGetGainX (float *pGain)
{
	int status = AVAL_STATUS_SUCCESS;
	int data;
	int flag = 0;
	float gain;
	
	// Check pGain Parameter
	if (pGain == NULL)
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_CAMERA, AVAL_STATUS_INVALID_PARAMETER);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, "Digital Gain NULL Parameter Error.\n");
		goto _DONE;
	}

	// Digital Gain取得
	data = IN32 (FPGA_DOG_GAIN_ADRS) & FPGA_DOG_GAIN_MASK;
	if (data & FPGA_DOG_GAIN_CODE)
	{
		flag = 1;
		data &= ~FPGA_DOG_GAIN_CODE;
	}

	gain = (float)DOG_GAIN_REG_TO_VALUE (data);

	// 負数?
	if (flag == 1)
		gain = 0 - gain;

	 *pGain = gain;

_DONE:
	return (status);
}


//**********************************************************************************
// Gain設定(レジスタ値)
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		gain				：ゲイン
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int digitalSetGainReg (unsigned int gain)
{
	int status = AVAL_STATUS_SUCCESS;

	OUT32 (FPGA_DOG_GAIN_ADRS, (gain & FPGA_DOG_GAIN_MASK));

	return (status);
}


//**********************************************************************************
// Gain取得(レジスタ値)
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		pGain				：ゲインを格納するポインタ
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int digitalGetGainReg (unsigned int *pGain)
{
	int status = AVAL_STATUS_SUCCESS;

	// Check pGain Parameter
	if (pGain == NULL)
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_CAMERA, AVAL_STATUS_INVALID_PARAMETER);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, "Digital Reg Gain NULL Parameter Error.\n");
		goto _DONE;
	}

	*pGain = IN32 (FPGA_DOG_GAIN_ADRS) & FPGA_DOG_GAIN_MASK;

_DONE:
	return (status);
}


//**********************************************************************************
// Digital Offset設定(オフセット2)
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		offset				：オフセット
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int digitalSetOffset (int offset)
{
	int status = AVAL_STATUS_SUCCESS;
	unsigned int black;
	int offset2Min, offset2Max;
	int data;
	int bit, shift;

	// Offset Max/Min
	if ((status = dogGetOffset2MaxMin (&offset2Min, &offset2Max)) != AVAL_STATUS_SUCCESS)
		goto _DONE;

	// Check offset Parameter
	if ((offset < offset2Min) || (offset > offset2Max))
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_CAMERA, AVAL_STATUS_INVALID_PARAMETER);
		sprintf (gLogMsgBuff, "Digital Offset(%d) Parameter Error.(Min:%d / Max:%d)\n", offset, offset2Min, offset2Max);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, gLogMsgBuff);
		goto _DONE;
	}

	// 黒レベル取得
	//@@@1ffcGetBlackTarget (&black);

	// Bit数取得
	if ((status = aoiGetBitWidth (&bit)) != AVAL_STATUS_SUCCESS)
		goto _DONE;

	// シフト数取得
	if ((status = aoiGetShift12 (bit, &shift)) != AVAL_STATUS_SUCCESS)
		goto _DONE;

	// 設定値
	//@@@1data = black + (offset << shift);
	data = offset << shift;

	// 最小値調整
	if (data < DOG_OFFSET2_14BIT_MIN)
		data = DOG_OFFSET2_14BIT_MIN;

	// 最大値調整
	if (data > DOG_OFFSET2_14BIT_MAX)
		data = DOG_OFFSET2_14BIT_MAX;

	// Digital Offset2設定
	OUT32 (FPGA_DOG_OFFSET2_ADRS, data);

_DONE:
	return (status);
}


//**********************************************************************************
// Digital Offset取得(オフセット2)
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		pOffset				：オフセットを格納するポインタ
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int digitalGetOffset (int *pOffset)
{
	int status = AVAL_STATUS_SUCCESS;
	unsigned int black;
	int data;
	int bit, shift;
	int dataI;

	// Check pOffset Parameter
	if (pOffset == NULL)
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_CAMERA, AVAL_STATUS_INVALID_PARAMETER);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, "Digital Offset NULL Parameter Error.\n");
		goto _DONE;
	}

	// Bit数取得
	if ((status = aoiGetBitWidth (&bit)) != AVAL_STATUS_SUCCESS)
		goto _DONE;

	// シフト数取得
	if ((status = aoiGetShift12 (bit, &shift)) != AVAL_STATUS_SUCCESS)
		goto _DONE;

	// 黒レベル取得
	//@@@1ffcGetBlackTarget (&black);
	
	// 設定値
	data = IN32 (FPGA_DOG_OFFSET2_ADRS);
	//@@@1data -= black;
	
	if ((data & FPGA_DOG_OFFSET2_SIGN_BIT) != 0)
	{
		dataI = -1;
		dataI <<= (FPGA_DOG_OFFSET2_BIT_MAX - shift);
	}
	else
	{
		dataI = 0;
	}
	
	data >>= shift;
	data |= dataI;


	// Digital Offset取得
	*pOffset = data;

_DONE:
	return (status);
}

// eof
