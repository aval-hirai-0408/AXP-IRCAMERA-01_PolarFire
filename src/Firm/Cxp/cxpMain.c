//**********************************************************************************
//
//                         Camera Program
//
//      Copyright (c) 2014 - 2026 AVAL DATA Corporation All Right Reserved.
//
// The distribution policy is described in the file "COPYING"
// furnished with this package.
// 
// cxpMain.c - CXP Main Program
//**********************************************************************************

//----------------------------------------------------------------------------------
// includes
//----------------------------------------------------------------------------------
#include "../Common/common.h"
#include "../GigE/user.h"
#include "../GigE/gev.h"
#include "../GigE/gige.h"
#include "cxp.h"


#if defined (IF_CXP)

//----------------------------------------------------------------------------------
// globals
//----------------------------------------------------------------------------------
char deviceFirmwareVersion[32]={0};		// For ALL instances
char deviceUserID[32]={0};				// For DeviceUserID
char deviceVersion[32]={0};				// For DeviceVersion

// GigE EEPROM Default Data
unsigned char gXmlFileName1 [CXP_XML_URL_SIZE];
unsigned char gXmlFileName2 [CXP_XML_URL_SIZE];
unsigned char gXmlFileNameUpdate [CXP_XML_URL_SIZE];

int gLinkStatusCheck = 0;
int gCxpCmdProcessFlag = 0;
int gCxpIntProcsFlag = 0;
unsigned int gXMLSize = 0;

//----------------------------------------------------------------------------------
// externs
//----------------------------------------------------------------------------------
extern unsigned int xmlStartAddress;
extern unsigned int xmlSize;
extern unsigned char xmlURL[];
extern unsigned int xmlStartAddressSecond;
extern unsigned int xmlSizeSecond;
extern unsigned char xmlURLSecond[];

// ---- Global variables for File Access Control --------------------------------
extern unsigned int fileSelector;
extern unsigned int fileSel[];
extern unsigned int fileExec[];
extern unsigned int fileMode[];
extern unsigned int* fileBuffer[];
extern unsigned int fileOffset[FileSelector_MAX][FileOperationeSelector_MAX];
extern unsigned int fileLength[FileSelector_MAX][FileOperationeSelector_MAX];
extern unsigned int fileStatus[FileSelector_MAX][FileOperationeSelector_MAX];
extern unsigned int fileResult[FileSelector_MAX][FileOperationeSelector_MAX];
extern unsigned int fileSize[];

// ---- Global variables for Device Control ------------------------------------
extern unsigned int DeviceIndicatorMode_Selecotr;

// --  Global Flash variables -------------
extern unsigned int Flash_UserSetSelector;
extern unsigned int Flash_UserSetLoad;
extern unsigned int Flash_UserSetSave;
extern unsigned int Flash_UserSetDefault;

// --  Global Counter variables -------------
extern unsigned int Counter_CounterSelector;

// --  Global LUTControl variables -------------
extern unsigned int LUTSelector_Selector;
extern unsigned int LUTFormat_Selector;

// --  Global FlatFiledCorrectionControl variables -------------
extern unsigned int FlatFieldCorrection_Selector;
extern unsigned int FlatFieldCorrectionBrightAdjustment_Lumi;
extern unsigned int FlatFieldCorrectionModeSelector;

// --  Global DefectivePixeiControl variables -------------
extern unsigned int DefectPixelCorrection_Selector;
extern unsigned int DefectPixelCorrection_AdjustFfcSelector;
extern unsigned int DefectPixelCorrection_AdjustBrightSelector;

// --  Global High Speed Mode variables -------------
#if defined (MODE_FRAMERATE_HIGH_SPEED)
extern int gHighSpeedMode;
extern int gHighSpeedModeLineCount;
#endif

// ---- Global DRRS for variables  -------------------------
#if defined (MODE_SENSOR_DRRS)
extern int gDrrsMode;
#endif

extern miv_plic_instance_t g_plic;


//----------------------------------------------------------------------------------
// Function Define
//----------------------------------------------------------------------------------
extern int ElectricalComplianceTest_st;


//**********************************************************************************
//	CXP Main
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		-
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int cxpMain (void)
{
	int status = AVAL_STATUS_SUCCESS;
	int port = 0;
	char fpgaVer[FPGA_VERSION_SIZE+1];

	//------------------------------------------------------------
	// CPU1 Boot Flag
	//------------------------------------------------------------
	OUT32 (FIRM_DATA_CPU1_BOOT_FLAG, 0);
	
	//------------------------------------------------------------
	// Make the version string of the camera
	//------------------------------------------------------------
	sprintf (deviceVersion,"%s",MAIN_VERSION);
	fpgaVersion (fpgaVer);
	sprintf (deviceFirmwareVersion,"%s;%s;%s",FIRM_VERSION,fpgaVer,FIRM_DATA_BOARD_VERSION_ADRS);

	//------------------------------------------------------------
	// CPU1 Boot Flag
	//------------------------------------------------------------
	OUT32 (FIRM_DATA_CPU1_BOOT_FLAG, 1);

	//------------------------------------------------------------
	// CXP IP Initialize
	//------------------------------------------------------------
    cxpIpInitialize ();

	//------------------------------------------------------------
	// User Init
	//------------------------------------------------------------
    cxpUserInit ();

	//------------------------------------------------------------
	// CXP Init2
	//------------------------------------------------------------
    cxpInitialize2 ();

	//------------------------------------------------------------
	// CXP Command FIFO Reset
	//------------------------------------------------------------
	cxpCmdFifoReset ();

	//------------------------------------------------------------
	// CXP Interrupt Enable
	//------------------------------------------------------------
    MIV_PLIC_enable_irq (&g_plic, MIV_PLIC_EXT2_IRQn);
	
	//------------------------------------------------------------
	// CXP Rx Interrupt Enable
	//------------------------------------------------------------
	cxpSetRecvIntMode (MODE_ENABLE);
		
	//------------------------------------------------------------
	// Set LED
	//------------------------------------------------------------
	cxpSetBootEnd ();
	
	//------------------------------------------------------------
	// Main Loop
	//------------------------------------------------------------
    cmd ();

	return (status);
}


//**********************************************************************************
//	CXP User Init
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		-
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int cxpUserInit (void)
{
	int status = AVAL_STATUS_SUCCESS;
	int i, j;
	unsigned int address2nd;
	unsigned char regAddress8 = 0;
	unsigned int xmlDemilitor = 0;
	unsigned int xmlCount = 0;
	char str16[16 + 1] = { 0 };
	char strXMLAddress[10] = { 0 };
	char strXMLSize[6] = { 0 };
	unsigned int *ptrL;
	unsigned int swapData32;

	//------------------------------------------------------------
	// CXP Parameter Initialize
	//------------------------------------------------------------
	cxpInitializeImageParam ();


	//------------------------------------------------------------
	// DeviceIndicatorMode_Selecotr
	//------------------------------------------------------------
	DeviceIndicatorMode_Selecotr = DeviceIndicatorMode_Active;


	//------------------------------------------------------------
	// User Selector
	//------------------------------------------------------------
	Flash_UserSetSelector = CAMERA_SAVE_USER_NUM;
	Flash_UserSetLoad = 0;
	Flash_UserSetSave = 0;
	Flash_UserSetDefault = CAMERA_SAVE_USER_NUM;


	//------------------------------------------------------------
	// Counter
	//------------------------------------------------------------
#if defined (MODE_GENICAM_COUNTER)
	Counter_CounterSelector = IN32(GENICAM_COUNTER_SELECT_ADRS);
#endif


	//------------------------------------------------------------
	// LUT
	//------------------------------------------------------------
#if defined (MODE_LUT)

	#if defined (MODE_LUT_NUMBER_FIX)

	LUTSelector_Selector = LUT_SELECT_NUM;
	
	#else // #if defined (MODE_LUT_NUMBER_FIX)
 
	LUTSelector_Selector = Flash_UserSetSelector;

	if (LUTSelector_Selector == 0)
		LUTFormat_Selector = LUT_FORMAT_INC;
	else
		lutGetFormat(Flash_UserSetSelector, (int*) &LUTFormat_Selector);

	#endif // #if defined (MODE_LUT_NUMBER_FIX)

#endif // #if defined (MODE_LUT)


	//------------------------------------------------------------
	// FFC
	//------------------------------------------------------------
#if defined (MODE_FFC)
	FlatFieldCorrectionBrightAdjustment_Lumi = (u32) IN32(FIRM_DATA_FFC_WHITE_ADRS);
	FlatFieldCorrectionModeSelector = IN32 (FIRM_DATA_FFC_CORECTION_MODE_ADRS);

	address2nd = 0x0;
	cameraParamUserReadMem(CAMERA_SAVE_USER_NUM, CAMERA_SAVE_FFC_NUMBER_ADRS, (unsigned int*) &address2nd, (unsigned int*) &FlatFieldCorrection_Selector);
#endif


	//------------------------------------------------------------
	// DPC
	//------------------------------------------------------------
#if defined (MODE_DPC)
	address2nd = 0x0;
	cameraParamUserReadMem(CAMERA_SAVE_USER_NUM, CAMERA_SAVE_DPC_NUMBER_ADRS, (unsigned int*) &address2nd, (unsigned int*) &DefectPixelCorrection_Selector);

	DefectPixelCorrection_AdjustFfcSelector = 0;
	DefectPixelCorrection_AdjustBrightSelector = 0;
#endif


	//---------------------------------------------------------------
	// Global High Speed Mode variables
	//---------------------------------------------------------------
#if defined (MODE_FRAMERATE_HIGH_SPEED)
	// Mode取得
	if (sensorGetFrameRateHighSpeedMode (&gHighSpeedMode) != AVAL_STATUS_SUCCESS)
		gHighSpeedMode = MODE_DISABLE;

	// Line Count取得
	if (gHighSpeedMode == MODE_ENABLE)
	{
		if (aoiGetHeight (&gHighSpeedModeLineCount) != AVAL_STATUS_SUCCESS)
			gHighSpeedModeLineCount = FRAME_RATE_HIGH_SPEED_MODE_LINE_COUNT_DEFAULT_CXP;
	}
	else
	{
		gHighSpeedModeLineCount = FRAME_RATE_HIGH_SPEED_MODE_LINE_COUNT_DEFAULT_CXP;
	}
#endif


	//---------------------------------------------------------------
	// DRRSモード取得
	//---------------------------------------------------------------
#if defined (MODE_SENSOR_DRRS)
	sensorGetDrrs (&gDrrsMode);
#endif

	
	//---------------------------------------------------------------
	// Reads the first XML URL to the eeprom
	//local:ABA-013V-GE_Rev_1_0.xml;61700000;709C9?SchemaVersion=1.0.0
	//------------------------------------------------------------
	memset((void*) xmlURL, 0, 512);
	memset((void*) gXmlFileName1, 0, CXP_XML_URL_SIZE);
	memset((void*) gXmlFileName2, 0, CXP_XML_URL_SIZE);
	memset((void*) gXmlFileNameUpdate, 0, CXP_XML_URL_SIZE);

	// XML File Name取得
	if ((status = qspiFlashRead((unsigned int)FLASH_XML_FILE_NAME_ADRS, (unsigned char*)gXmlFileName1, (unsigned int) CXP_XML_URL_SIZE)) != AVAL_STATUS_SUCCESS)
	{
		memset((void*) gXmlFileName1, 0, CXP_XML_URL_SIZE);
	}

	for (i = 0; i < CXP_XML_URL_SIZE; i++)
	{
		regAddress8 = gXmlFileName1[i];
		gXmlFileName2[i] = regAddress8;

		xmlURL[i] = regAddress8;
		if (i < 6)
		{
			xmlCount++;
			if (xmlCount == 6)
			{
				xmlDemilitor++;
				xmlCount = 0;
			}
		}
		else if (xmlDemilitor == 1)
		{
			//strXMLFile[xmlCount] = regAddress8;  // *.xml;
			xmlCount++;
			if (regAddress8 == ';')
			{
				//strXMLFile[xmlCount - 1] = '\0';
				xmlDemilitor++;
				xmlCount = 0;
			}
		}
		else if (xmlDemilitor == 2)
		{
			strXMLAddress[xmlCount] = regAddress8;  // 61000000;
			xmlCount++;
			if (regAddress8 == ';')
			{
				strXMLAddress[xmlCount - 1] = '\0';
				xmlDemilitor++;
				xmlCount = 0;
			}
		}
		else if (xmlDemilitor == 3)
		{
			strXMLSize[xmlCount] = regAddress8;  // 1DF1;
			xmlCount++;
			//if (regAddress8 == '?')
			if (regAddress8 == 'S')
			{
				strXMLSize[xmlCount - 1] = '\0';
				xmlDemilitor++;
				xmlCount = 0;
				
				if (sscanf (strXMLSize, "%x", &gXMLSize) != 1)
					gXMLSize = 0;
			}
		}
		else
		{
			// Done to parse the XML URL string
			if (regAddress8 == '\0')
				break;
		}
	}

	if (i < CXP_XML_URL_SIZE)
	{
		xmlURL[++i] = '\n';
		xmlStartAddress = strtol(strXMLAddress, (char**) &str16, 16);
		xmlSize = strtol(strXMLSize, (char**) &str16, 16);

		// Copy the second XML URL from the first
		xmlStartAddressSecond = strtol(strXMLAddress, (char**) &str16, 16);
		xmlSizeSecond = strtol(strXMLSize, (char**) &str16, 16);
		memcpy((void*) xmlURLSecond, (void*) xmlURL, 512);

		// XML Data Read
		sprintf (gLogMsgBuff, "XML File Name : %s / Adrs : 0x%08x / Size : 0x%08x\n", gXmlFileName1, xmlStartAddress, xmlSize);
		cameraLogMsg (MSG_LEVEL_INFO, __FILE__, __func__, __LINE__, status, gLogMsgBuff);

		// XML Load
		if (gXMLSize > FLASH_XML_SIZE)
			gXMLSize = FLASH_XML_SIZE;

		qspiFlashRead (FLASH_XML_ADRS, (unsigned char *)FIRM_XML_FILE_ADRS, gXMLSize);

		// Swap
		ptrL = (unsigned int *)FIRM_XML_FILE_ADRS;
		for (i=0; i<(gXMLSize/4); i++, ptrL++)
		{
			swapData32 = SWAP_L (*ptrL);
			*ptrL = swapData32;
		}
		
		if ((gXMLSize%4) != 0)
		{
			swapData32 = SWAP_L (*ptrL);
			*ptrL = swapData32;
		}
	}
	else
	{
		memset((void*) gXmlFileName1, 0, CXP_XML_URL_SIZE);
		memset((void*) gXmlFileName2, 0, CXP_XML_URL_SIZE);
	}
	
	// ---- Initiates Global variables for File Access Control --------------------------------
	fileSelector = 0;
	for (i = 0; i < FileSelector_MAX; i++)
	{
		fileSel[i] = FileSelector_SYSTEM;	// FileOperationSelector
		fileExec[i] = 0;					// No execution
		fileMode[i] = FileOpenMode_Read;	// Default is read access
		fileSize[i] = 0;					// 0 zero byte as Default size of a file

		// Allocates the memories of LUT for the table 1
		switch (i)
		{
			//------------------------------------------------------------
			// FPGA
			//------------------------------------------------------------
			case FileSelector_FPGA:
				fileBuffer[i] = (unsigned int *)FIRM_UPDATE_ADRS;

				#if !defined (MODE_FLASH_WRITE_COPY)
				fileBuffer[i]++;
				#endif

				//memset((void*) fileBuffer[i], 0, FIRM_UPDATE_SIZE);
				break;

			//------------------------------------------------------------
			// XML
			//------------------------------------------------------------
			case FileSelector_XML:
				fileBuffer[i] = fileBuffer[FileSelector_FPGA];	// FileSelector_FPGAで確保した領域を使用
				break;

			//------------------------------------------------------------
			// LUT
			//------------------------------------------------------------
			case FileSelector_LUTLuminance0:
				fileBuffer[i] = fileBuffer[FileSelector_FPGA];	// FileSelector_FPGAで確保した領域を使用
				break;

			//------------------------------------------------------------
			// FFC
			//------------------------------------------------------------
			case FileSelector_FFC0:
				fileBuffer[i] = fileBuffer[FileSelector_FPGA];	// FileSelector_FPGAで確保した領域を使用
				break;

			//------------------------------------------------------------
			// DPC
			//------------------------------------------------------------
			case FileSelector_DPC0:
				fileBuffer[i] = fileBuffer[FileSelector_FPGA];	// FileSelector_FPGAで確保した領域を使用
				break;

			//------------------------------------------------------------
			// Spectrum Wave Information
			//------------------------------------------------------------
			case FileSelector_SPECTRUM_WAVE:
				fileBuffer[i] = fileBuffer[FileSelector_FPGA];	// FileSelector_FPGAで確保した領域を使用
				break;

			//------------------------------------------------------------
			// IF FPGA
			//------------------------------------------------------------
			case FileSelector_IF_FPGA:
				fileBuffer[i] = fileBuffer[FileSelector_FPGA];	// FileSelector_FPGAで確保した領域を使用
				break;

			//------------------------------------------------------------
			// Default
			//------------------------------------------------------------
			default:
				fileBuffer[i] = 0;
				break;
			}

		for (j = 0; j < FileOperationeSelector_MAX; j++)
		{
			fileOffset[i][j] = 0;
			fileLength[i][j] = 0;
			fileStatus[i][j] = 0;
			fileResult[i][j] = 0;
		}
	}

	return (status);
}



//**********************************************************************************
//	Get Link Num
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		pCount			：リンク数を格納するポインタ
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int cxpGetLinkCount (unsigned int *pCount)
{
	int status = AVAL_STATUS_SUCCESS;
	int linkStatus;
	int port;
	unsigned int count;

	// Check pCount Parameter
	if (pCount == NULL)
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_CXP, AVAL_STATUS_INVALID_PARAMETER);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, "CXP Get Link Count NULL Parameter Error.\n");
		goto _DONE;
	}

	count = 0;
	for (port=0; port<CXP_PORT_COUNT; port++)
	{
		// ケーブル接続状態取得
		if ((status = cxpGetCableConnection (port, &linkStatus)) != AVAL_STATUS_SUCCESS)
			goto _DONE;

		if (linkStatus == 1)
			count++;
	}

	*pCount = count;

_DONE:
	return (status);
}


//**********************************************************************************
//	Cxpケーブル接続状態を取得
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		port				：ポート番号
//		pMode				：CXPケーブル接続状態を格納するポインタ
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int cxpGetCableConnection (int port, int *pMode)
{
	int status = AVAL_STATUS_SUCCESS;

	// Check port Parameter
	if ((port < CXP_PORT_MIN) || (port > CXP_PORT_MAX))
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_CXP, AVAL_STATUS_INVALID_PARAMETER);
		sprintf (gLogMsgBuff, "CXP Cable Connection port(%d) Parameter Error.(Min:%d / Max:%d)\n", port, CXP_PORT_MIN, CXP_PORT_MAX);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, gLogMsgBuff);
		goto _DONE;
	}

	// Check pDatapModeParameter
	if (pMode == NULL)
    {
		status = MAKE_ERROR_STATUS (AVAL_STATUS_CXP, AVAL_STATUS_INVALID_PARAMETER);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, "CXP Cable Connection pMode NULL Parameter Error.\n");
		goto _DONE;
    }

	// Cable Connection状態を取得する
	*pMode = 1;
	
_DONE:
	return (status);
}


//**********************************************************************************
//	CXP Packet Recive Interrupt
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		-
//	[ OUTPUT ]
//		-
//==================================================================================
int MIV_PLIC_EXT2_IRQHandler (void)
{
	unsigned int intState, intEaable;
	int exeFlag;
	
	// Get Interrupt Status
	intState = IN32 (FPGA_CXP_INT_STATUS_ADRS);

	// Get Interrupt Mode
	intEaable = IN32 (FPGA_CXP_INT_ENABLE_ADRS);
	
	// Mask
	intState &= intEaable;

	// RX Interrupt?
	if (intState & FPGA_CXP_INT_STATUS_RX_PACKET)
	{
		// Exeコマンド実行中？
		exeFlag = IN32 (FIRM_DATA_CXP_INT_FLAG);

		if (exeFlag == 1)
		{
			gCxpIntProcsFlag = 1;

			// コマンド処理中なので、割り込みルーチン内でコマンド解析
			cxpProcs (0);
			
			gCxpIntProcsFlag = 0;
		}
	}
	
	return (EXT_IRQ_KEEP_ENABLED);
}


//**********************************************************************************
//	CXP Packet Recive Interrupt Mode
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		mode : 0 = Interrupt Disable / 1 = Interrupt Enable
//	[ OUTPUT ]
//		-
//==================================================================================
int cxpSetRecvIntMode (int mode)
{
	int status = AVAL_STATUS_SUCCESS;
	unsigned int data32;

	// Check data Parameter
	if ((mode != MODE_ENABLE) && (mode != MODE_DISABLE))
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_CXP, AVAL_STATUS_INVALID_PARAMETER);
		sprintf (gLogMsgBuff, "CXP Packet Recive Int mode(%d) Parameter Error.(Disable:%d / Enable:%d)\n", mode, MODE_DISABLE, MODE_ENABLE);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, gLogMsgBuff);
		goto _DONE;
	}

	// Get Interrupt Mode
	data32 = IN32 (FPGA_CXP_INT_ENABLE_ADRS);
	
	if (mode == MODE_ENABLE)
		data32 |= FPGA_CXP_INT_ENABLE_RX_PACKET;
	else
		data32 &= ~FPGA_CXP_INT_ENABLE_RX_PACKET;
	
	// Set Interrupt Mode
	OUT32 (FPGA_CXP_INT_ENABLE_ADRS, data32);
	
_DONE:
	return (status);
}


//**********************************************************************************
//	CXP IP Initialize
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		-
//	[ OUTPUT ]
//		-
//==================================================================================
int cxpIpInitialize (void)
{
	int status = AVAL_STATUS_SUCCESS;
	int i;
	unsigned int data32;
	char c;
	unsigned int data, wsize;
		
	// CoaXPress IP Reset Cancel
	data = IN32 (FPGA_CXP_TOP_CTRL_ADRS);
	data &= ~FPGA_CXP_TOP_CTRL_RSTN;
	OUT32 (FPGA_CXP_TOP_CTRL_ADRS, data);

	for (i=0; i<FPGA_CXP_TOP_CTRL_RSTN_TIMEOUT; i++)
	{
		data = IN32 (FPGA_CXP_TOP_CTRL_ADRS);
		data &= (FPGA_CXP_TOP_CTRL_RSTN_STATUS | FPGA_CXP_TOP_CTRL_PIX_RSTN_STATUS | FPGA_CXP_TOP_CTRL_TX0_RSTN_STATUS);

		// Check Status
		if (data == (FPGA_CXP_TOP_CTRL_RSTN_STATUS | FPGA_CXP_TOP_CTRL_PIX_RSTN_STATUS | FPGA_CXP_TOP_CTRL_TX0_RSTN_STATUS))
			break;
		
		usDelay (1000);
	}
	
	if (i >= FPGA_CXP_TOP_CTRL_RSTN_TIMEOUT)
	{
		status = MAKE_ERROR_STATUS (AVAL_STATUS_CXP, AVAL_STATUS_TIMEOUT);
		cameraLogMsg (MSG_LEVEL_ERROR, __FILE__, __func__, __LINE__, status, "CXP Reset Cancel Timeout Error.\n");
	}

	return (status);
}


//**********************************************************************************
//	Cmd Execute Procs
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		-
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int cmdExecuteInit (void)
{
	int status = AVAL_STATUS_SUCCESS;

	// Execute
	OUT32 (FIRM_DATA_CMD_EXE_FLAG, 1);
	OUT32 (FIRM_DATA_CXP_INT_FLAG, 1);

_DONE:
	return (status);
}


//**********************************************************************************
//	Cmd Execute Done
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		-
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int cmdExecuteDone (void)
{
	int status = AVAL_STATUS_SUCCESS;

	// Execute Clear
	OUT32 (FIRM_DATA_CMD_EXE_FLAG, 0);
	OUT32 (FIRM_DATA_CXP_INT_FLAG, 0);

	return (status);
}


//**********************************************************************************
//	Cmd Execute Done Only
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		-
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int cmdExecuteDoneOnly (void)
{
	int status = AVAL_STATUS_SUCCESS;

	// Execute Clear
	OUT32 (FIRM_DATA_CMD_EXE_FLAG, 0);

	return (status);
}


//**********************************************************************************
//	Cmd Execute Status
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		pStatus				：コマンドステータスを格納するポンタ
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int cmdExecuteStatus (void)
{
	int status;
	
	status = IN32 (FIRM_DATA_CMD_EXE_FLAG);

	return (status);
}


extern  unsigned int StreamPacketSizeMax_st;
extern  unsigned int StreamPacketSizeMaxSave_st;

//**********************************************************************************
//	Check Stream Packet Size
//----------------------------------------------------------------------------------
//	[ INPUT ]
//		-
//	[ OUTPUT ]
//		AVAL_STATUS_SUCCESS	：正常終了
//		上記以外				：異常終了
//==================================================================================
int cxpCheckStreamPacketSize (void)
{
	int status = AVAL_STATUS_SUCCESS;
	int widthSize, heightSize;
	int bit, bitSize;
	int packetSize, calcPacketSize;
	int amari;
	unsigned int data32;

	// Get Width Size
	if ((status = aoiGetWidth (&widthSize)) != AVAL_STATUS_SUCCESS)
		goto _DONE;

	// Get Height Size
	if ((status = aoiGetHeight (&heightSize)) != AVAL_STATUS_SUCCESS)
		goto _DONE;

	// Get Bit
	if ((status = aoiGetBitWidth (&bit)) != AVAL_STATUS_SUCCESS)
		goto _DONE;
	
	if (bit == 8)
		bitSize = 1;
	else
		bitSize = 2;

	// Get Packet Size
	data32 = IN32(FPGA_CXP_S0_FLAG_SID_MZXSIZE_ADRS);
	data32 &= 0xffff0000;
	packetSize = data32 >> 16;

	amari = (((widthSize * heightSize * bitSize) / 4) + 25 + (2 * heightSize)) % (packetSize/4 - 8);

	//@@@1
	//DEBUG_PRINT_FORCE("amari = %d\n", amari);
	//DEBUG_PRINT_FORCE("StreamPacketSizeMax_st = 0x%x\n", StreamPacketSizeMax_st);
	//DEBUG_PRINT_FORCE("packetSize = 0x%x\n", packetSize);
	//DEBUG_PRINT_FORCE("widthSize = %d\n", widthSize);
	//DEBUG_PRINT_FORCE("heightSize = %d\n", heightSize);
	//DEBUG_PRINT_FORCE("bitSize = %d\n", bitSize);
	//@@@1
	
	if (amari == 1)
	{
		if (packetSize == StreamPacketSizeMaxSave_st)
		{
			calcPacketSize = StreamPacketSizeMax_st - 0x10;
			StreamPacketSizeMax_st -= 0x10;
		}
		else
		{
			calcPacketSize = StreamPacketSizeMaxSave_st;
		}

		data32 &= 0xffff;
		data32 |= (calcPacketSize << 16);
		OUT32 (FPGA_CXP_S0_FLAG_SID_MZXSIZE_ADRS, data32);

		//@@@1
		//DEBUG_PRINT_FORCE("@StreamPacketSizeMax_st = 0x%x\n", StreamPacketSizeMax_st);
		//DEBUG_PRINT_FORCE("@packetSize = 0x%x\n", packetSize);
		//DEBUG_PRINT_FORCE("@calcPacketSize = 0x%x\n", calcPacketSize);
		//DEBUG_PRINT_FORCE("@Data = 0x%x\n", data32);
		//@@@1
	}

_DONE:
	return (status);
}


#endif // #if defined (IF_CXP)

// eof
