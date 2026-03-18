/******************************************************************************
 *
 * Copyright (C) 2018 Xilinx, Inc.  All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
 * XILINX  BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 * WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF
 * OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 * Except as contained in this notice, the name of the Xilinx shall not be used
 * in advertising or otherwise to promote the sale, use or other dealings in
 * this Software without prior written authorization from Xilinx.
 *
 ******************************************************************************/
/****************************************************************************/
/**
 *
 * @file xrfdc_mts_example.c
 *
 * RFSoC MultiTile Sync Example test application
 *
 * This example calls the RFdc Multi-tile-sync (MTS) API with the
 * following configuration:
 * Tiles to Sync: DAC0, DAC1, ADC0, ADC1, ADC2, ADC3.
 * <pre>
 *
 * MODIFICATION HISTORY:
 *
 * Ver   Who    Date     Changes
 * ----- -----  -------- -----------------------------------------------------
 * 3.1   jm     01/24/18 First release
 * 5.0   sk     09/05/18 Rename XRFdc_MTS_RMW_DRP as XRFdc_ClrSetReg.
 * 5 0   mus    08/18/18 Updated to remove xparameters.h dependency for linux
 *                       platform.
 *
 * </pre>
 *
 *****************************************************************************/

/***************************** Include Files ********************************/

#include "xparameters.h"
#include "rfsoc_cfg.h"
#include "io_control.h"
#include "platform_drivers.h"
#include "intr_define.h"
#include "INTR_IRQHandler.h"
#include "xscugic.h"
#include "intr_inital.h"
#include "spi_ctrl.h"
#include "xtime_l.h"
#include "xrfdc.h"
#include "xsdps.h"
#include "xadc.h"
#include "gps_read.h"
#include "xuartps.h"
/************************** Constant Definitions ****************************/

/*
 * The following constants map to the XPAR parameters created in the
 * xparameters.h file. They are defined here such that a user can easily
 * change all the needed parameters in one place.
 */

#define RFDC_DEVICE_ID 	XPAR_XRFDC_0_DEVICE_ID

/**************************** Type Definitions ******************************/


/***************** Macros (Inline Functions) Definitions ********************/


/************************** Function Prototypes *****************************/

/************************** Variable Definitions ****************************/
uint32_t axi_lite_addr = XPAR_AXI_LITEV3_0_BASEADDR;
extern spi_device lmk04828_spi,ad5683_spi;
uint32_t sw_ver=0x00;
fsm_status fsm=IDEL;
extern int intr_irq_proc();
extern XRFdc RFdcInstPtr;
uint64_t FS_ADC[2] = { 4915.2e6, 4915.2e6 };
uint64_t FS_DAC[2];
uint16_t auxdac = 1600;
uint32_t sample_rate[2] = { 122.88e6, 122.88e6 };
uint32_t clock_1pps;
uint16_t extern_pa = 0;
uint32_t refclk_ext = 10e6;
uint16_t temp_thd = 50;
uint16_t div_vcxo;
uint16_t div_ref;
uint32_t refclk=122.88e6;
uint32_t ref_ext_en = 2;
uint32_t txatt[4] = { 76000, 76000, 76000, 76000};
uint32_t rxgain[4] = { 0, 0, 0, 0};
XUartPs GpsUart;
/****************************************************************************/
/**
 *
 * Main function that invokes the MTS example in this file.
 *
 * @param	None.
 *
 * @return
 *		- XRFDC_SUCCESS if the example has completed successfully.
 *		- XRFDC_FAILURE if the example has failed.
 *
 * @note		None.
 *
 *****************************************************************************/
int main(void)
{

	int Status;
	printf("**************************************************\n");
	printf("*******IQX8400 XDMA SPLIT CH4 begin MOD V3!!!********\n");
	printf("**************************************************\n");
	printf("Please wait...\n");
	platform_init();
	gpio_set_value(TRX_SW, 1);
	gpio_set_value(FDDTDD_SW, 1);
	gpio_set_value(TRX_SW2, 1);
	gpio_set_value(FDDTDD_SW2, 1);
	gpio_set_value(LMK_RESET, 0);
	gpio_set_value(TCXO_SW, 0);
	mdelay(500);

	/*
	 * GPS UART setup: Try 115200 first (saved from previous boot).
	 * Only switch baud if GPS is unconfigured (factory 9600).
	 * No flash saves — RAM only.
	 */
	XUartPs_Config *UartConfig = XUartPs_LookupConfig(XPAR_PSU_UART_1_DEVICE_ID);
	XUartPs_CfgInitialize(&GpsUart, UartConfig, UartConfig->BaseAddress);
	XUartPs_SetBaudRate(&GpsUart, 115200);

	{
		u32 base = GpsUart.Config.BaseAddress;
		int i;
		uint8_t diag_buf[512];

		/* Flush stale data, then wait for fresh UBX frames */
		{ uint8_t _fb[256]; while (XUartPs_Recv(&GpsUart, _fb, sizeof(_fb)) > 0); }
		mdelay(1500);
		int diag_n = XUartPs_Recv(&GpsUart, diag_buf, sizeof(diag_buf));
		int ubx_count = 0;
		for (i = 0; i < diag_n - 1; i++)
			if (diag_buf[i] == 0xB5 && diag_buf[i+1] == 0x62) ubx_count++;

		if (ubx_count > 0) {
			printf("GPS: already configured at 115200 (%d bytes, %d UBX frames), skipping setup\n",
					diag_n, ubx_count);
		} else {
			/*
			 * No UBX at 115200 — GPS is at factory 9600, do baud switch.
			 * 1. Send CFG-PRT at 9600 to switch GPS to 115200
			 * 2. Switch PS UART1 to 115200
			 * 3. Send CFG-MSG to enable NAV-PVT at 1Hz
			 * No flash save — config is RAM only, resets on GPS power cycle.
			 */
			printf("GPS: no UBX at 115200, switching from factory 9600...\n");

			/* CFG-PRT: 115200 baud, UBX+NMEA output */
			uint8_t cfg_prt_115200[] = {
				0xB5, 0x62, 0x06, 0x00, 0x14, 0x00,
				0x01, 0x00, 0x00, 0x00, 0xD0, 0x08, 0x00, 0x00,
				0x00, 0xC2, 0x01, 0x00,  /* baudRate = 115200 */
				0x07, 0x00,              /* inProtoMask: UBX+NMEA+RTCM */
				0x03, 0x00,              /* outProtoMask: UBX+NMEA */
				0x00, 0x00, 0x00, 0x00,
				0xC0, 0x7E               /* checksum */
			};
			/* CFG-MSG: enable NAV-PVT at 1Hz on UART1 */
			uint8_t cfg_msg_pvt[] = {
				0xB5, 0x62, 0x06, 0x01, 0x08, 0x00,
				0x01, 0x07, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00,
				0x18, 0xE1
			};

			/* Send CFG-PRT at 9600 to switch GPS to 115200 */
			XUartPs_SetBaudRate(&GpsUart, 9600);
			{ uint8_t _fb[256]; while (XUartPs_Recv(&GpsUart, _fb, sizeof(_fb)) > 0); }
			for (i = 0; i < (int)sizeof(cfg_prt_115200); i++)
				XUartPs_SendByte(base, cfg_prt_115200[i]);
			mdelay(100);

			/* Switch PS UART1 to 115200 to match GPS */
			XUartPs_SetBaudRate(&GpsUart, 115200);
			mdelay(100);
			{ uint8_t _fb[256]; while (XUartPs_Recv(&GpsUart, _fb, sizeof(_fb)) > 0); }

			/* Enable NAV-PVT at 1Hz */
			for (i = 0; i < (int)sizeof(cfg_msg_pvt); i++)
				XUartPs_SendByte(base, cfg_msg_pvt[i]);
			mdelay(200);
			{ uint8_t _fb[256]; while (XUartPs_Recv(&GpsUart, _fb, sizeof(_fb)) > 0); }

			/* Verify */
			mdelay(1500);
			diag_n = XUartPs_Recv(&GpsUart, diag_buf, sizeof(diag_buf));
			ubx_count = 0;
			for (i = 0; i < diag_n - 1; i++)
				if (diag_buf[i] == 0xB5 && diag_buf[i+1] == 0x62) ubx_count++;
			printf("GPS: %d bytes at 115200, %d UBX frames — %s\n", diag_n, ubx_count,
					ubx_count > 0 ? "OK" : "WARNING: no UBX detected");
		}
	}

	gpio_set_value(LMK_REF_SELECT0, 0); //CLKIN0 EXTERNAL
	gpio_set_value(LMK_REF_SELECT1, 0);
	gpio_set_value(LMK_SYNC, 0);
	printf("**************************************************\n");
	printf("*********get fpga temp and ctrl pwm!!!***************\n");
	printf("**************************************************\n");
	Status = xadc_initial(XPAR_PSU_AMS_DEVICE_ID);
	if (Status == 0) {
		printf("Xadc Setup PASSED\r\n");
	}
	uint16_t temp;
	xadc_read_temp(&temp);
	printf("fpga temperature=%d\n", temp);
	if (temp >= temp_thd && temp < temp_thd + 40) {
		AXI_REG_WRITE(axi_lite_addr, 66 * 4, 5000 - (temp - temp_thd) * 125);
	} else if (temp < temp_thd) {
		AXI_REG_WRITE(axi_lite_addr, 66 * 4, 5000);
	} else {
		AXI_REG_WRITE(axi_lite_addr, 66 * 4, 0);
	}
	printf("**************************************************\n");
	printf("***************config system clock****************\n");
	printf("**************************************************\n");
	int32_t val;
	val = iic_init(IIC_DEVICE_ID);
	if (val == 0) {
		printf("IIC Setup PASSED\r\n");
		uint8_t iicdata[2];
		for (int i = 0; i < sizeof(iicdata); i++) {
			val = i2c_reg_read(0x50, i, &iicdata[i]);
			mdelay(10);
		}
		auxdac = iicdata[0] | (iicdata[1] << 8);
		printf("auxdac value read from eeprom %d\n", auxdac);
		if (auxdac >= 2000 || auxdac < 1000)
			auxdac = 1850;
	}
	auxdac = auxdac_update_register(&ad5683_spi, auxdac);
	auxdac = auxdac_update_register(&ad5683_spi, auxdac);
	printf("**************************************************\n");
	printf("*****************setup Converter******************\n");
	printf("**************************************************\n");
	Status = main_rf();
	for (int i = 0; i < 2; i++) {
		change_baseSampleFreq(&RFdcInstPtr, i, FS_ADC[i]);
		printf("RF_ID%d,DAC converter samplerate=%ldHz\n", i, FS_DAC[i]);
		printf("RF_ID%d,ADC converter samplerate=%ldHz\n", i, FS_ADC[i]);
		Status = ChangeSampleFreq(&RFdcInstPtr, i, refclk, sample_rate[i]);
	}
	AXI_REG_WRITE(axi_lite_addr, 28 * 4, 0); 					//int_dec_value
	AXI_REG_WRITE(axi_lite_addr, 3 * 4, sample_rate[0]); 		//sample_1pps
	AXI_REG_WRITE(axi_lite_addr, 29 * 4, sample_rate[0] / 4); 	//clock_1pps
	AXI_REG_WRITE(axi_lite_addr, 88 * 4, 0); 					//int_dec_value
	AXI_REG_WRITE(axi_lite_addr, 81 * 4, sample_rate[0]); 		//sample_1pps
	//set yunsdr axi lite
	printf("**************************************************\n");
	printf("***************set yunsdr axi lite****************\n");
	printf("**************************************************\n");
	val_out = AXI_REG_READ(axi_lite_addr, 0);
	printf("The SDR model is %d(2x2) rev V3!\n", val_out & 0xFFFF);
	val_out = AXI_REG_READ(axi_lite_addr, 98 * 4);
	printf("The FPGA firmware version=0x%8x\n", val_out);
	val_out = AXI_REG_READ(axi_lite_addr, 99 * 4);
	printf("The fw lasted build at %02x:%02x:%02x\n", val_out >> 16 & 0xff,
			val_out >> 8 & 0xff, val_out & 0xff);
	printf("The sw lasted build at %s %s\n", __TIME__, __DATE__);
	AXI_REG_WRITE(axi_lite_addr, 2 * 4, 0);			//pps_disable
	AXI_REG_WRITE(axi_lite_addr, 11 * 4, 0); 		//rx_nots
	//	AXI_REG_WRITE(axi_lite_addr, 62 * 4, 0x0);  //freeze
	//	AXI_REG_WRITE(axi_lite_addr, 62 * 4, 0xF);  //freeze
	//	AXI_REG_WRITE(axi_lite_addr, 27 * 4, 1);	//rx_ramp
	for (int i = 0; i < 2; i++) {
		//set yunsdr axi lite
		AXI_REG_WRITE(axi_lite_addr, i == 0 ? 65 * 4 : 68 * 4, 0);
		mdelay(1);
		AXI_REG_WRITE(axi_lite_addr, i == 0 ? 65 * 4 : 68 * 4, 1);
		mdelay(1);
		AXI_REG_WRITE(axi_lite_addr, i == 0 ? 65 * 4 : 68 * 4, 0);
		printf("RFID%d,The MAX sample rate is %d Hz\n", i,
				(uint32_t) (FS_ADC[i] / 5));
		printf("RFID%d,The sample rate is %d Hz\n", i,
				AXI_REG_READ(axi_lite_addr, i == 0 ? 3 * 4 : 81 * 4));
		AXI_REG_WRITE(axi_lite_addr, i == 0 ? 48 * 4 : 69 * 4, 1024 * 1024
				* 1000
		);
		printf("RFID%d,The rx buffer size is %d Byte\n", i,
				AXI_REG_READ(axi_lite_addr, i == 0 ? 48 * 4 : 69 * 4));
		AXI_REG_WRITE(axi_lite_addr, i == 0 ? 10 * 4 : 67 * 4, 1); 	//tx_reset
//		AXI_REG_WRITE(axi_lite_addr, i == 0 ? 7 * 4 : 84 * 4, 0);	//rx_reset
//		AXI_REG_WRITE(axi_lite_addr, i == 0 ? 6 * 4 : 83 * 4, 4096);//rx_length
//		AXI_REG_WRITE(axi_lite_addr, i == 0 ? 4 * 4 : 82 * 4, 0x3); //rx_chan_en
//		AXI_REG_WRITE(axi_lite_addr, i == 0 ? 7 * 4 : 84 * 4, 1);	//rx_reset
//		AXI_REG_WRITE(axi_lite_addr, i == 0 ? 1 * 4 : 80 * 4, 1); //mtime_start
	}
	Status = intr_inital();
	if (Status == 0) {
		printf("ScuGic Interrupt Setup PASSED\n");
	}
	val = AXI_REG_READ(axi_lite_addr, 31 * 4);
	while ((val & 0x1) != 0x1) {
		printf("PCIE linkup failed!");
		xadc_read_temp(&temp);
		printf("; temp=%d\n", temp);
		mdelay(1000);
		val = AXI_REG_READ(axi_lite_addr, 31 * 4);
	}
	printf("IQX8400 PCIE link status=0x%x, successful\n", val);
	val = AXI_REG_READ(axi_lite_addr, 30 * 4);
	while (val != 1) {
		printf("PL DDR4 initial failed!val=%d", val);
		xadc_read_temp(&temp);
		printf(" temp=%d\n", temp);
		mdelay(1000);
		val = AXI_REG_READ(axi_lite_addr, 30 * 4);
	}
	printf("PL DDR4 initial successful!\n");
	printf("IQX8400 initial successful!\n");
	AXI_REG_WRITE(axi_lite_addr, 30 * 4, 1); 	//config done
	if (ref_ext_en == 0)
		printf("REF_SELECT=VCTCXO internal clkin2\n");
	else if (ref_ext_en == 1)
		printf("REF_SELECT=SATA external clkin1\n");
	else if (ref_ext_en == 2)
		printf("REF_SELECT=JA1 external clkin0\n");
	else if (ref_ext_en == 3)
		printf("Warning:REF_SELECT=VCXO clock!!!\n");
	xadc_read_temp(&temp);
	printf("fpga temperature=%d\n", temp);
	gps_info info;
	val = gps_read_info_ubl(&info);
	if (val == 0)
		printf("warning: GPS is unlocked!\n");
	else {
		printf("GPS is locked successfully!\n");
		printf("GPS_UTC:%4d-%02d-%02d,%02d:%02d:%02d,",
				info.g_location.time_24h.year, info.g_location.time_24h.month,
				info.g_location.time_24h.day, info.g_location.time_24h.hour,
				info.g_location.time_24h.minute,
				info.g_location.time_24h.second);
		printf("Longitude=%0.3f,Latitude=%0.3f,Altitude:%0.3fm",
				info.g_location.longitude_f_ubl, info.g_location.latitude_f_ubl,
				info.g_location.height_sealevel_f);
		printf("The number of satellites is %d \n",
				info.g_status.num_satellite);
		if (info.g_status.gnss_fix_type == 3) {
			printf("GPS in 3D Fix Mode!\n");
		} else if (info.g_status.gnss_fix_type == 2) {
			printf("GPS in 2D Fix Mode!\n");
		}
	}
	XTime tEnd, tCur;
	int time_flag = 0;
	int j;
	while (1) {
		switch (fsm) {
		case IDEL:
			if (!time_flag) {
				XTime_GetTime(&tCur);
				time_flag = 1;
			} else {
				XTime_GetTime(&tEnd);
				if ((tEnd - tCur) >= COUNTS_PER_SECOND) {
					printf("\nrx over:");
					printf("%d,", AXI_REG_READ(axi_lite_addr, 36 * 4));
					printf("%d,", AXI_REG_READ(axi_lite_addr, 37 * 4));
					printf(";rx count(MB):");
					printf("%.2f,",
							(double) AXI_REG_READ(axi_lite_addr, 44 * 4) / 1024
									/ 1024 * 32);
					printf("%.2f,",
							(double) AXI_REG_READ(axi_lite_addr, 45 * 4) / 1024
									/ 1024 * 32);
					printf("tx under:");
					for (j = 1; j <= 4; j++)
						printf("%d, ",
								AXI_REG_READ(axi_lite_addr, (31 + j) * 4));
					printf("; tx over:");
					for (j = 1; j <= 4; j++)
						printf("%d,",
								AXI_REG_READ(axi_lite_addr, (17 + j) * 4));
					printf("; tx count(MB):");
					for (j = 1; j <= 4; j++)
						printf("%.2f,",
								(double) AXI_REG_READ(axi_lite_addr,
										(39 + j) * 4) / 1024 / 1024);
					xadc_read_temp(&temp);
					printf("; fpga temp=%d", temp);
					if (temp >= temp_thd && temp < temp_thd + 40) {
						AXI_REG_WRITE(axi_lite_addr, 66 * 4,
								5000 - (temp - temp_thd) * 125);
					} else if (temp < temp_thd) {
						AXI_REG_WRITE(axi_lite_addr, 66 * 4, 5000);
					} else {
						AXI_REG_WRITE(axi_lite_addr, 66 * 4, 0);
					}
					val = AXI_REG_READ(axi_lite_addr, 31 * 4);
					if ((val & 0x1) != 1) {
						printf("; PCIE linkup failed!");
					}
					val = AXI_REG_READ(axi_lite_addr, 30 * 4);
					if ((val & 0x1) != 1) {
						printf("; PL DDR4 initial failed!");
					}
					printf("; adc_over_volt=0x%0x; %d",
							AXI_REG_READ(axi_lite_addr, 9 * 4),
							AXI_REG_READ(axi_lite_addr, 66 * 4));
					printf("\n");
					val = gps_read_info_ubl(&info);
					printf("GPS: fix=%d sats=%d lat=%0.5f lon=%0.5f alt=%0.1fm",
							info.g_status.gnss_fix_type,
							info.g_status.num_satellite,
							info.g_location.latitude_f_ubl,
							info.g_location.longitude_f_ubl,
							info.g_location.height_sealevel_f);
					if (val)
						printf(" UTC:%4d-%02d-%02d,%02d:%02d:%02d",
								info.g_location.time_24h.year,
								info.g_location.time_24h.month,
								info.g_location.time_24h.day,
								info.g_location.time_24h.hour,
								info.g_location.time_24h.minute,
								info.g_location.time_24h.second);
					printf("\n");
					time_flag = 0;
				}
			}
			break;
		case CMD_IRQ:
			intr_irq_proc(intr_cmd_param,&fsm);
			break;
		default:
			break;
		}
	}
	return XRFDC_SUCCESS;
}
