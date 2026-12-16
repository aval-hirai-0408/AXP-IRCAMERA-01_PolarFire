//**********************************************************************************
//
//                              Camera Program
//
//      Copyright (c) 2014 - 2026 AVAL DATA Corporation All Right Reserved.
//
// The distribution policy is described in the file "COPYING"
// furnished with this package.
//
// voltageIfBoard.c - Voltage If Board Program
//**********************************************************************************

//----------------------------------------------------------------------------------
// includes
//----------------------------------------------------------------------------------
#include "../Common/common.h"


#if defined (MODE_VOLTAGE_IF_BOARD)
//----------------------------------------------------------------------------------
// defines
//----------------------------------------------------------------------------------
#define FPGA_VOLT_IF_LSB					(305.18)


//----------------------------------------------------------------------------------
// globals
//----------------------------------------------------------------------------------
int gBoardVoltStatus = 0;


//**********************************************************************************
// Interface Board 電圧初期化
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		pData				：電圧値を格納するポインタ
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int voltIfInitialize (void)
{
	int status = AVAL_STATUS_SUCCESS;

	gBoardVoltStatus = status;

	return (status);
}


//**********************************************************************************
// Interface Board +5.0V Voltage取得
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		pData				：電圧値を格納するポインタ
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int voltIfGet5_0 (double *pData)
{
	int status = AVAL_STATUS_SUCCESS;
	unsigned int data;
	double dataD;

	// Check pData Parameter
	if (pData == NULL)
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_BOARD, AVAL_STATUS_INVALID_PARAMETER);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, "Interface Board +5.0V NULL Parameter Error.\n");
		goto _DONE;
	}

	// Interface Board +5.0V Voltage取得
	data = IN32 (FPGA_GPIO_VOLT0_ADRS);
	dataD = (data >> 16) & FPGA_GPIO_VOLT_MASK;
	*pData = dataD * FPGA_VOLT_IF_LSB * 22.523; 
	*pData /= 1000000.0; 

_DONE:
	return (status);
}


//**********************************************************************************
// Interface Board +24.0V Voltage取得
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		pData				：電圧値を格納するポインタ
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int voltIfGet24_0 (double *pData)
{
	int status = AVAL_STATUS_SUCCESS;
	unsigned int data;
	double dataD;

	// Check pData Parameter
	if (pData == NULL)
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_BOARD, AVAL_STATUS_INVALID_PARAMETER);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, "Interface Board +24.0V NULL Parameter Error.\n");
		goto _DONE;
	}

	// Interface Board +24.0V Voltage取得
	data = IN32 (FPGA_GPIO_VOLT0_ADRS);
	dataD = data & FPGA_GPIO_VOLT_MASK;
	*pData = dataD * FPGA_VOLT_IF_LSB * 113.208; 
	*pData /= 1000000.0; 

_DONE:
	return (status);
}


//**********************************************************************************
// Interface Board +1.8V Voltage取得
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		pData				：電圧値を格納するポインタ
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int voltIfGet1_8 (double *pData)
{
	int status = AVAL_STATUS_SUCCESS;
	unsigned int data;
	double dataD;

	// Check pData Parameter
	if (pData == NULL)
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_BOARD, AVAL_STATUS_INVALID_PARAMETER);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, "Interface Board +1.8V NULL Parameter Error.\n");
		goto _DONE;
	}

	// Interface Board +1.8V Voltage取得
	data = IN32 (FPGA_GPIO_VOLT1_ADRS);
	dataD = (data >> 16) & FPGA_GPIO_VOLT_MASK;
	*pData = dataD * FPGA_VOLT_IF_LSB; 
	*pData /= 1000000.0; 

_DONE:
	return (status);
}


//**********************************************************************************
// Interface Board +3.3V Voltage取得
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		pData				：電圧値を格納するポインタ
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int voltIfGet3_3 (double *pData)
{
	int status = AVAL_STATUS_SUCCESS;
	unsigned int data;
	double dataD;

	// Check pData Parameter
	if (pData == NULL)
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_BOARD, AVAL_STATUS_INVALID_PARAMETER);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, "Interface Board +3.3V NULL Parameter Error.\n");
		goto _DONE;
	}

	// Interface Board +3.3V Voltage取得
	data = IN32 (FPGA_GPIO_VOLT1_ADRS);
	dataD = data & FPGA_GPIO_VOLT_MASK;
	*pData = dataD * FPGA_VOLT_IF_LSB; 
	*pData /= 1000000.0; 
	*pData += 2.5; 

_DONE:
	return (status);
}


//**********************************************************************************
// Interface Board +1.25V Voltage取得
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		pData				：電圧値を格納するポインタ
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int voltIfGet1_25 (double *pData)
{
	int status = AVAL_STATUS_SUCCESS;
	unsigned int data;
	double dataD;

	// Check pData Parameter
	if (pData == NULL)
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_BOARD, AVAL_STATUS_INVALID_PARAMETER);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, "Interface Board +1.25V NULL Parameter Error.\n");
		goto _DONE;
	}

	// Interface Board +1.25V Voltage取得
	data = IN32 (FPGA_GPIO_VOLT2_ADRS);
	dataD = data & FPGA_GPIO_VOLT_MASK;
	*pData = dataD * FPGA_VOLT_IF_LSB; 
	*pData /= 1000000.0; 

_DONE:
	return (status);
}


//**********************************************************************************
// Interface Board Voltage取得
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		-
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int voltIfBoardShow (void)
{
	int status = AVAL_STATUS_SUCCESS;
	double data;

	DEBUG_PRINT_FORCE ("\n[Interface Board Voltage]\n\n");

	if (gInterFaceID == INTERFACE_CXP)
	{
		// +5.0V Voltage取得
		if ((status = voltIfGet5_0 (&data)) == AVAL_STATUS_SUCCESS)
			DEBUG_PRINT_FORCE ("   +5.0V                     %.3f [v]\n\n", data);
		else
			DEBUG_PRINT_FORCE ("   +5.0V                     Error\n\n");

		// +24.0V Voltage取得
		if ((status = voltIfGet24_0 (&data)) == AVAL_STATUS_SUCCESS)
			DEBUG_PRINT_FORCE ("   +24.0V                    %.3f [v]\n\n", data);
		else
			DEBUG_PRINT_FORCE ("   +24.0V                    Error\n\n");

		// +1.8V Voltage取得
		if ((status = voltIfGet1_8 (&data)) == AVAL_STATUS_SUCCESS)
			DEBUG_PRINT_FORCE ("   +1.8V                     %.3f [v]\n\n",data);
		else
			DEBUG_PRINT_FORCE ("   +1.8V                     Error\n\n");

		// +3.3V Voltage取得
		if ((status = voltIfGet3_3 (&data)) == AVAL_STATUS_SUCCESS)
			DEBUG_PRINT_FORCE ("   +3.3V                     %.3f [v]\n\n",data);
		else
			DEBUG_PRINT_FORCE ("   +3.3V                     Error\n\n");

		// +1.25V Voltage取得
		if ((status = voltIfGet1_25 (&data)) == AVAL_STATUS_SUCCESS)
			DEBUG_PRINT_FORCE ("   +1.25V                    %.3f [v]\n\n",data);
		else
			DEBUG_PRINT_FORCE ("   +1.25V                    Error\n\n");
	}

	DEBUG_PRINT_FORCE ("\n");

	return (status);
}

#endif // #if defined (MODE_VOLTAGE_IF_BOARD)

// eof
