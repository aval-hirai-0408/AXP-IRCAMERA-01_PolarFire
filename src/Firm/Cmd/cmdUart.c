//**********************************************************************************
//
//                         Camera Program
//
//      Copyright (c) 2014 - 2026 AVAL DATA Corporation All Right Reserved.
//
// The distribution policy is described in the file "COPYING"
// furnished with this package.
//
// cmdUart.c - UART Program
//**********************************************************************************

//----------------------------------------------------------------------------------
// includes
//----------------------------------------------------------------------------------
#include "../Common/common.h"


//----------------------------------------------------------------------------------
// defines
//----------------------------------------------------------------------------------
#define UART_TEST_BUFF_SIZE	(256)


//**********************************************************************************
//	UART Test
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		str						：文字列を格納するポインタ
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS		：正常終了
//		上記以外					：異常終了
//==================================================================================
int cmdDiagUart (void *str)
{
	int status = AVAL_STATUS_SUCCESS;
	unsigned char *sendBuff = NULL;
	unsigned char *recvBuff = NULL;
	unsigned int tloop;
	int sentCount, recvCount;
	unsigned int i;
	unsigned char *sPtrL;
	unsigned char *rPtrL;
	unsigned char dataL;
	int port = 0;
	unsigned int loop;

	// wait 5sec
	usDelay (5000000);

	// ループ回数取得
	loop = atoi ((char *)str);

	// メモリ確保
	if ((sendBuff = (unsigned char *)malloc (UART_TEST_BUFF_SIZE)) == NULL)
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_UART, AVAL_STATUS_RESOURCE_EXHAUSTED);
		sprintf (gLogMsgBuff, "UART Memory Request Error\n");
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, gLogMsgBuff);
		goto _DONE;
	}

	// メモリ確保
	if ((recvBuff = (unsigned char *)malloc (UART_TEST_BUFF_SIZE)) == NULL)
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_UART, AVAL_STATUS_RESOURCE_EXHAUSTED);
		sprintf (gLogMsgBuff, "UART Memory Request Error\n");
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, gLogMsgBuff);
		goto _DONE;
	}

MORE:
	for (tloop=0; tloop<loop; tloop++)
	{
		//DEBUG_PRINT("--------------------UART Loop = %d--------------------\n", tloop);

		//----------------------------------------
		// データ作成
		//----------------------------------------
		sPtrL = (unsigned char *)sendBuff;
		dataL = 0;
		for (i=0; i<UART_TEST_BUFF_SIZE; i++, sPtrL++, dataL++)
			*sPtrL = dataL;

		// 送信
		if ((sentCount = uartSend (port, sendBuff, UART_TEST_BUFF_SIZE)) != UART_TEST_BUFF_SIZE)
		{
			status = MAKE_ERROR_STATUS (AVAL_STATUS_UART, AVAL_STATUS_NO_DATA);
			sprintf (gLogMsgBuff, "UART Send Error\n");
			cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, gLogMsgBuff);
			goto _DONE;
		}

		// 受信
		if ((recvCount = uartRecv (port, recvBuff, UART_TEST_BUFF_SIZE)) != UART_TEST_BUFF_SIZE)
		{
			status = MAKE_ERROR_STATUS (AVAL_STATUS_UART, AVAL_STATUS_NO_DATA);
			sprintf (gLogMsgBuff, "UART Recv Error\n");
			cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, gLogMsgBuff);
			goto _DONE;
		}

		// コンペア
		sPtrL = (unsigned char *)sendBuff;
		rPtrL = (unsigned char *)recvBuff;
		for (i=0; i<UART_TEST_BUFF_SIZE; i++, sPtrL++, rPtrL++)
		{
			if (*sPtrL != *rPtrL)
			{
				status = MAKE_ERROR_STATUS (AVAL_STATUS_UART, AVAL_STATUS_COMPARE);
				sprintf (gLogMsgBuff, "UART Compare Error.\nAdrs=0x%x\nSend=0x%x\nRecv=0x%x\n", i, *sPtrL, *rPtrL);
				cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, gLogMsgBuff);
				goto _DONE;
			}
		}
	}

	if (loop == 0xffffffff)
		goto MORE;

_DONE:
	if (sendBuff != NULL)
		free (sendBuff);

	if (recvBuff != NULL)
		free (recvBuff);

	return (status);
}

// eof
