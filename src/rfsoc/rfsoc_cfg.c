/*
 * rfsoc_configure.c
 *
 *  Created on: Mar 20, 2020
 *      Author: lym
 */

/**
 * @brief Change the NCO Frequency.
 * @param usecs .
 * @return Status.
 */
#include <math.h>
#include "rfsoc_cfg.h"
#include "clkwiz.h"
#include "platform_drivers.h"
#include "spi_ctrl.h"
#include "io_control.h"
uint32_t clk_wiz_addr[2] = { XPAR_CLK_WIZ_BASEADDR, XPAR_CLK_WIZ1_BASEADDR };
#define RFDC_DEVICE_ID 	XPAR_XRFDC_0_DEVICE_ID
extern XRFdc RFdcInstPtr;
extern uint64_t FS_ADC[2];
extern uint64_t FS_DAC[2];
XRFdc_DSA_Settings SettingsPtr;
extern spi_device lmk04828_spi;
extern uint16_t extern_pa;
extern uint16_t div_vcxo;
extern uint16_t div_ref;
extern uint16_t auxdac;
extern uint32_t ref_ext_en;
extern uint32_t refclk;
uint32_t refclk_adc;
uint32_t refclk_dac;
extern uint32_t refclk_ext;
extern uint32_t txatt[4];
extern uint32_t rxgain[4];
static uint64_t cmd_inford;
XRFdc_Mixer_Settings Mixer_Settings;
double Freq_set;
uint32_t nco_nyquist, datapath;
uint32_t get_Tile_Id(char param_no) {
	uint32_t id = 0;
	id = (param_no >> 1) & 0x03;
	return id;
}

uint32_t get_Block_Id(char param_no) {
	uint32_t id = 0;
	id = param_no & 0x01;
	return id;
}
void my_metal_default_log_handler(enum metal_log_level level,
		const char *format, ...)
{
	char msg[1024];
	char msgOut[1048];
	char *outPtr;
	int i;

	va_list args;
	static const char *level_strs[] = {
			"metal: emergency: ",
			"metal: alert: ",
			"metal: critical: ",
			"metal: error: ",
			"metal: warning: ",
			"metal: notice: ",
			"metal: info: ",
			"metal: debug: ",
	};

	va_start(args, format);
	vsnprintf(msg, sizeof(msg), format, args);
	va_end(args);

	//replace single \n with \n\r
	outPtr = msgOut;
	for(i=0; i<1024; i++) {
		// if /n/r or /r/n combo
		if ((msg[i] == '\r' && msg[i+1] == '\n') ||
				(msg[i] == '\n' && msg[i+1] == '\r')) {
			*outPtr++ = msg[i++];
		} else if(msg[i] == '\n') {
			//if first char in string is \n, then remove
			if(i==0) {
				continue;
			} else {
				*outPtr++ = '\r';
			}
		}
		*outPtr++ = msg[i];
		if(msg[i] == 0) {
			break;
		}
	}
	//if line doesn't end with \n\r, then add it
	if( (msg[i-1] != '\n') && (msg[i-1] != '\r') ) {
		*(outPtr-1) = '\r';
		*outPtr++ = '\n';
		*outPtr++ = 0;
	}

	if (level <= METAL_LOG_EMERGENCY || level > METAL_LOG_DEBUG)
		level = METAL_LOG_EMERGENCY;

	xil_printf("%s%s", level_strs[level], msgOut);
}
#define RFDC_DEVICE_ID 	XPAR_XRFDC_0_DEVICE_ID
XRFdc RFdcInstPtr;
int RFdcDcp_initial(XRFdc *RFdcInstPtr,u16 RFdcDeviceId)
{
	s32 Status;
	XRFdc_Config *ConfigPtr;
//	XRFdc RFdcInst;      /* RFdc driver instance */
//	RFdcInstPtr = &RFdcInst;
#ifndef __BAREMETAL__
	struct metal_device *device;
	struct metal_io_region *io;
	int ret = 0;
#endif
	struct metal_init_params init_param = { .log_level = METAL_LOG_DEBUG,
			.log_handler = my_metal_default_log_handler, };
	if (metal_init(&init_param)) {
		printf("metal_init Failure\n\r");
	}
	ConfigPtr = XRFdc_LookupConfig(RFdcDeviceId);
	if (ConfigPtr == NULL) {
		return XRFDC_FAILURE;
	}

	Status = XRFdc_CfgInitialize(RFdcInstPtr, ConfigPtr);
	if (Status != XRFDC_SUCCESS) {
		printf("RFdc Init Failure\n\r");
	}

#ifndef __BAREMETAL__
	ret = metal_device_open(BUS_NAME, RFDC_DEV_NAME, &device);
	if (ret) {
		printf("ERROR: Failed to open device %s.\n", DeviceName);
		return XRFDC_FAILURE;
	}

	/* Map RFDC device IO region */
	io = metal_device_io_region(device, 0);
	if (!io) {
		printf("ERROR: Failed to map RFDC regio for %s.\n",
				device->name);
		return XRFDC_FAILURE;
	}
	RFdcInstPtr->device = device;
	RFdcInstPtr->io = io;
#endif
	return 0;
}
int main_rf(void) {
	int Status = RFdcDcp_initial(&RFdcInstPtr, RFDC_DEVICE_ID);
	if (Status == 0)
		printf("rf initial Successful\n");
	return Status;
}
u32 XRFdc_ChangeNCOFreq(XRFdc *InstancePtr, u32 Type, u32 Tile_Id, u32 Block_Id,
		double Freq_set,u32 nco_nyquist,u32 datapath) {
	u32 Status;
	if (XRFdc_SetNyquistZone(InstancePtr, Type, Tile_Id, Block_Id,
			nco_nyquist) != XST_SUCCESS)
		printf("Tile_Id=%d,Block_Id=%d,SetNZone fail\n", Tile_Id, Block_Id);
	if (Type == XRFDC_DAC_TILE)
		if (XRFdc_SetDataPathMode(InstancePtr, Tile_Id, Block_Id,
				datapath) != XST_SUCCESS)
			printf("Tile_Id=%d,Block_Id=%d,XRFdc_SetDataPathMode fail\n",
					Tile_Id, Block_Id);
	XRFdc_Mixer_Settings Mixer_Settings;
	if (XRFdc_GetMixerSettings(InstancePtr, Type, Tile_Id, Block_Id,
			&Mixer_Settings) != XRFDC_SUCCESS) {
		return XRFDC_FAILURE;
	}
	// Make sure the mixer settings update use the Tile event
	Mixer_Settings.EventSource = XRFDC_EVNT_SRC_TILE;//XRFDC_EVNT_SRC_SYSREF;
	Mixer_Settings.Freq = Freq_set; //unit is MHz
	Status = XRFdc_SetMixerSettings(InstancePtr, Type, Tile_Id, Block_Id,
			&Mixer_Settings);
	if (Status != XRFDC_SUCCESS) {
		return XRFDC_FAILURE;
	}
	Status = XRFdc_ResetNCOPhase(InstancePtr, Type, Tile_Id, Block_Id);
	if (Status != XST_SUCCESS)
		printf("Reset Type=%d NCO Tile#%d block%d fail\n", Type, Tile_Id,
				Block_Id);
	XRFdc_UpdateEvent(InstancePtr, Type, Tile_Id, Block_Id, XRFDC_EVENT_MIXER);
	return Status;
}
u32 XRFdc_ChangeNCOPhase(XRFdc *InstancePtr, u32 Type, u32 Tile_Id,
		u32 Block_Id, double Phase_offset) {
	u32 Status;
	XRFdc_Mixer_Settings Mixer_Settings;
	Status = XRFdc_GetMixerSettings(InstancePtr, Type, Tile_Id, Block_Id,
			&Mixer_Settings);
	if (Status != XRFDC_SUCCESS) {
		return XRFDC_FAILURE;
	}
	// Make sure the mixer settings update use the Tile event
	Mixer_Settings.EventSource = XRFDC_EVNT_SRC_TILE;//XRFDC_EVNT_SRC_SYSREF;
	Mixer_Settings.PhaseOffset = Phase_offset; //double -180~180
	Status = XRFdc_SetMixerSettings(InstancePtr, Type, Tile_Id, Block_Id,
			&Mixer_Settings);
	if (Status != XRFDC_SUCCESS) {
		return XRFDC_FAILURE;
	}
	Status = XRFdc_ResetNCOPhase(InstancePtr, Type, Tile_Id, Block_Id);
	if (Status != XST_SUCCESS)
		printf("Reset Type=%d NCO Tile#%d block%d Phase_offset fail\n", Type,
				Tile_Id, Block_Id);
	XRFdc_UpdateEvent(InstancePtr, Type, Tile_Id, Block_Id, XRFDC_EVENT_MIXER);
	return Status;
}
u32 ChangeSampleFreq(XRFdc *RFdcInstPtr, uint32_t rf_id, uint32_t refclk,
		uint32_t sample_rate) {
	uint32_t Tile_Id_Base = rf_id << 1;
	uint32_t Tile_Id, Block_Id;
	for (Tile_Id = Tile_Id_Base; Tile_Id < Tile_Id_Base + 2; Tile_Id++) {
		XRFdc_SetupFIFO(RFdcInstPtr, XRFDC_DAC_TILE, Tile_Id, 0);
		XRFdc_SetupFIFO(RFdcInstPtr, XRFDC_ADC_TILE, Tile_Id, 0);
//		XRFdc_ResetInternalFIFOWidth(RFdcInstPtr, XRFDC_DAC_TILE, Tile_Id, 0);
//		XRFdc_ResetInternalFIFOWidth(RFdcInstPtr, XRFDC_ADC_TILE, Tile_Id, 0);
//		XRFdc_Shutdown(RFdcInstPtr, XRFDC_DAC_TILE, Tile_Id);
//		XRFdc_Shutdown(RFdcInstPtr, XRFDC_ADC_TILE, Tile_Id);
	}
	uint32_t intr_dec = (uint32_t) (FS_ADC[rf_id] / sample_rate);
	printf("ID%d,FS_ADC=%ld,sample_rate=%d\n", rf_id, FS_ADC[rf_id], sample_rate);
	for (Tile_Id = Tile_Id_Base; Tile_Id < Tile_Id_Base + 2; Tile_Id++) {
		for (Block_Id = 0; Block_Id < 1; Block_Id++) {
			XRFdc_SetInterpolationFactor(RFdcInstPtr, Tile_Id, Block_Id * 2,
					intr_dec);
			printf("XRFdc_SetInterpolationFactor Tile#%d Block%d=%d\n", Tile_Id,
					Block_Id * 2, intr_dec);
			XRFdc_GetInterpolationFactor(RFdcInstPtr, Tile_Id, Block_Id * 2,
					&intr_dec);
			printf("XRFdc_GetInterpolationFactor Tile#%d Block%d=%d\n", Tile_Id,
					Block_Id, intr_dec);
		}
	}

	intr_dec = (uint32_t) (FS_ADC[rf_id] / sample_rate);
	for (Tile_Id = Tile_Id_Base; Tile_Id < Tile_Id_Base + 2; Tile_Id++) {
		for (Block_Id = 0; Block_Id < 1; Block_Id++) {
			XRFdc_SetDecimationFactor(RFdcInstPtr, Tile_Id, Block_Id, intr_dec);
			printf("XRFdc_SetDecimationFactor Tile#%d Block%d=%d\n", Tile_Id,
					Block_Id, intr_dec);
			XRFdc_GetDecimationFactor(RFdcInstPtr, Tile_Id, Block_Id,
					&intr_dec);
			printf("XRFdc_GetDecimationFactor Tile#%d Block%d=%d\n", Tile_Id,
					Block_Id, intr_dec);
		}
	}
	clkwiz(clk_wiz_addr[rf_id], refclk, sample_rate / 4);
	for (Tile_Id = Tile_Id_Base; Tile_Id < Tile_Id_Base + 2; Tile_Id++) {
		XRFdc_SetupFIFO(RFdcInstPtr, XRFDC_DAC_TILE, Tile_Id, 1);
		XRFdc_SetupFIFO(RFdcInstPtr, XRFDC_ADC_TILE, Tile_Id, 1);
//		XRFdc_StartUp(RFdcInstPtr, XRFDC_DAC_TILE, Tile_Id);
//		XRFdc_StartUp(RFdcInstPtr, XRFDC_ADC_TILE, Tile_Id);
	}
	return 0;
}

u32 qmc_settings(XRFdc *RFdcInstPtr, uint32_t rf_id, u32 Type) {
	u32 Status;
	uint32_t Tile_Id_Base = rf_id << 1;
	XRFdc_QMC_Settings QMCSettingsPtr;
	for (int i = Tile_Id_Base; i < Tile_Id_Base + 2; i++)
		for (int j = 0; j < 1; j++) {
			if (Type != 2)
				Status = XRFdc_GetQMCSettings(RFdcInstPtr, Type, i,
						j * (Type + 1), &QMCSettingsPtr);
			else
				Status = XRFdc_GetQMCSettings(RFdcInstPtr, XRFDC_DAC_TILE, i,
						j * (XRFDC_DAC_TILE + 1), &QMCSettingsPtr);
			printf("tile=%d,block=%d,EnableGain=%d\n", i, j,
					QMCSettingsPtr.EnableGain);
			printf("tile=%d,block=%d,GainCorrectionFactor=%f\n", i, j,
					QMCSettingsPtr.GainCorrectionFactor);
			if (Type == XRFDC_ADC_TILE) {
				QMCSettingsPtr.EnableGain = 1;
				QMCSettingsPtr.GainCorrectionFactor = 1.99;
			} else if (Type == XRFDC_DAC_TILE) {
				QMCSettingsPtr.EnableGain = 0;
				QMCSettingsPtr.GainCorrectionFactor = 0;
			} else if (Type == 2) {
				QMCSettingsPtr.EnableGain = 1;
				QMCSettingsPtr.GainCorrectionFactor = 1.9;
			}
			QMCSettingsPtr.EventSource = XRFDC_EVNT_SRC_TILE;
			if (Type != 2)
				Status = XRFdc_SetQMCSettings(RFdcInstPtr, Type, i,
						j * (Type + 1), &QMCSettingsPtr);
			else
				Status = XRFdc_SetQMCSettings(RFdcInstPtr, XRFDC_DAC_TILE, i,
						j * (XRFDC_DAC_TILE + 1), &QMCSettingsPtr);
		}
	for (int i = Tile_Id_Base; i < Tile_Id_Base + 2; i++)
		Status = XRFdc_UpdateEvent(RFdcInstPtr, Type, i, 0, XRFDC_EVENT_QMC);
	for (int i = Tile_Id_Base; i < Tile_Id_Base + 2; i++)
		for (int j = 0; j < 1; j++) {
			if (Type != 2)
				Status = XRFdc_GetQMCSettings(RFdcInstPtr, Type, i,
						j * (Type + 1), &QMCSettingsPtr);
			else
				Status = XRFdc_GetQMCSettings(RFdcInstPtr, XRFDC_DAC_TILE, i,
						j * (XRFDC_DAC_TILE + 1), &QMCSettingsPtr);
			printf("tile=%d,block=%d,EnableGain=%d,Status=%d\n", i, j,
					QMCSettingsPtr.EnableGain, Status);
			printf("tile=%d,block=%d,GainCorrectionFactor=%f\n", i, j,
					QMCSettingsPtr.GainCorrectionFactor);
		}
	return Status;
}
u32 change_baseSampleFreq(XRFdc *RFdcInstPtr, uint32_t rf_id,
		uint64_t sample_rate) {
	u32 Status;
	uint32_t Tile_Id_Base = rf_id << 1;
	double sample_rate_MHz = (double) sample_rate / 1e6;
	if (sample_rate == 3000e6 || sample_rate == 3200e6 || sample_rate == 4000e6
			|| sample_rate == 5000e6) {
		refclk = 200e6;
		refclk_adc = 200e6;
		refclk_dac = 200e6;
	} else if (sample_rate == 4915.2e6 || sample_rate == 4423.68e6
			|| sample_rate == 3932.16e6) {
		refclk = 122.88e6;
		refclk_adc = 122.88e6;
		refclk_dac = 122.88e6;
	} else if (sample_rate == 4800e6 || sample_rate == 4320e6
			|| sample_rate == 2880e6) {
		refclk = 240e6;
		refclk_adc = 240e6;
		refclk_dac = 240e6;
	}
	printf("refclk=%d\n", refclk);
	for (int i = Tile_Id_Base; i < Tile_Id_Base + 2; i++) {
		XRFdc_Shutdown(RFdcInstPtr, XRFDC_DAC_TILE, i);
		XRFdc_Shutdown(RFdcInstPtr, XRFDC_ADC_TILE, i);
	}
	printf("****change base samplerate to %ldKHz****\n",sample_rate/1000);
	uint32_t lock;
	if (Tile_Id_Base == 0) {
		lmk04828_init(&lmk04828_spi, refclk);
		lmk04828_calc_gcd(refclk_ext, &div_vcxo, &div_ref);
		lmk04828_update_clkin0(&lmk04828_spi, div_vcxo, div_ref);
		lmk04828_holdover_en(&lmk04828_spi, 0);
		int32_t lock_pll1 = -1;
		int32_t lock_pll2 = -1;
		uint32_t pll_cyc = 400;
		while (lock_pll1 != 1 || lock_pll2 != 1) { //
			lock_pll1 = lmk04828_spi_read(&lmk04828_spi, 0x182) >> 1 & 0x1;
			lock_pll2 = lmk04828_spi_read(&lmk04828_spi, 0x183) >> 1 & 0x1;
			pll_cyc--;
			mdelay(10);
			if (pll_cyc == 200 && lock_pll1 == 0) {
				printf("Change to internal ocxo\n");
				gpio_set_value(TCXO_SW, 1);
				spi_write24(&lmk04828_spi, 0x015700);	//vctcxo 10MHz
				spi_write24(&lmk04828_spi, 0x015828);	//10/0.25=40
				spi_write24(&lmk04828_spi, 0x015901);	//vcxo 96MHz
				spi_write24(&lmk04828_spi, 0x015A80);	//96/0.25=384
				gpio_set_value(LMK_REF_SELECT0, 0);		//CLKIN2 OCXO
				gpio_set_value(LMK_REF_SELECT1, 1);
				ref_ext_en = 0;
			} else if (pll_cyc == 0 && lock_pll1 == 0) {
				printf("Change to internal vcxo\n");
				gpio_set_value(TCXO_SW, 0);
				lmk04828_holdover_en(&lmk04828_spi, 1);
				lmk04828_update_man_dac(&lmk04828_spi, 1600);
				ref_ext_en = 3;
				break;
			}
		}
		printf("cyc=%d,read from rf1_lmk04828 pll1_lock=0x%x\n", pll_cyc,
				lock_pll1);
		printf("cyc=%d,read from rf1_lmk04828 pll2_lock=0x%x\n", pll_cyc,
				lock_pll2);
		if (ref_ext_en == 0)
			printf("REF_SELECT=VCTCXO internal clkin2\n");
		else if (ref_ext_en == 1)
			printf("REF_SELECT=SATA external clkin1\n");
		else if (ref_ext_en == 2)
			printf("REF_SELECT=JA1 external clkin0\n");
		else if (ref_ext_en == 3)
			printf("REF_SELECT=VCXO clock\n");
		gpio_set_value(LMK_SYNC, 0);
		mdelay(1);
		gpio_set_value(LMK_SYNC, 1);
		mdelay(1);
		gpio_set_value(LMK_SYNC, 0);
		lmk04828_update_sysref_pulse(&lmk04828_spi);
		gpio_set_value(LMK_SYNC, 0);
		lmk04828_set_sysref_shots(&lmk04828_spi, 0);
		mdelay(10);
	}
	//	XRFdc_DynamicPLLConfig
	for (int i = Tile_Id_Base; i < Tile_Id_Base + 2; i++) {
		Status = XRFdc_DynamicPLLConfig(RFdcInstPtr, XRFDC_ADC_TILE, i,
				XRFDC_INTERNAL_PLL_CLK, (double) refclk_adc / 1e6, sample_rate_MHz);
		printf("XRFdc_DynamicPLLConfig XRFDC_ADC_TILE%d Status=%d\n", i,
				Status);
	}
	for (int i = Tile_Id_Base; i < Tile_Id_Base + 2; i++) {
		Status = XRFdc_DynamicPLLConfig(RFdcInstPtr, XRFDC_DAC_TILE, i,
				XRFDC_INTERNAL_PLL_CLK, (double) refclk_dac / 1e6,
				sample_rate_MHz * 2);
		printf("XRFdc_DynamicPLLConfig XRFDC_DAC_TILE%d Status=%d\n", i,
				Status);
	}
	mdelay(100);
	for (int i = Tile_Id_Base; i < Tile_Id_Base + 2; i++) {
		Status = XRFdc_StartUp(RFdcInstPtr, XRFDC_ADC_TILE, i);
		printf("XRFdc_StartUp XRFDC_ADC_TILE%d  Status=%d\n", i, Status);
		Status = XRFdc_StartUp(RFdcInstPtr, XRFDC_DAC_TILE, i);
		printf("XRFdc_StartUp XRFDC_DAC_TILE%d  Status=%d\n", i, Status);
	}
	mdelay(100);
	for (int i = Tile_Id_Base; i < Tile_Id_Base + 2; i++) {
		XRFdc_GetPLLLockStatus(RFdcInstPtr, XRFDC_ADC_TILE, i, &lock);
		printf("XRFdc_GetPLLLockStatus XRFDC_ADC_TILE%d=%d\n", i, lock);
		XRFdc_GetPLLLockStatus(RFdcInstPtr, XRFDC_DAC_TILE, i, &lock);
		printf("XRFdc_GetPLLLockStatus XRFDC_DAC_TILE%d=%d\n", i, lock);
	}
	FS_DAC[rf_id] = round(
			RFdcInstPtr->DAC_Tile[Tile_Id_Base].PLL_Settings.SampleRate * 1e6)
			* 1e3;
	printf("****change DAC base samplerate to %ldHz complete****\n",
			FS_DAC[rf_id]);
	FS_ADC[rf_id] = round(
			RFdcInstPtr->ADC_Tile[Tile_Id_Base].PLL_Settings.SampleRate * 1e6)
			* 1e3;
	printf("****change ADC base samplerate to %ldHz complete****\n",
			FS_ADC[rf_id]);
#if 1
	Status = qmc_settings(RFdcInstPtr, rf_id, XRFDC_ADC_TILE);
	Status = qmc_settings(RFdcInstPtr, rf_id, XRFDC_DAC_TILE);
	uint64_t freq_dac = 1500e6; //get_tx_lo_freq(Tile_Id_Base);
	uint64_t freq_adc = 1500e6; //get_rx_lo_freq(Tile_Id_Base);
	for (int i = Tile_Id_Base; i < Tile_Id_Base + 2; i++) {
		set_tx_lo_freq(&freq_dac, i);
		set_rx_lo_freq(&freq_adc, i);
		set_tx_attenuation(txatt[i], i);
		set_rx_rf_gain(txatt[i], i);

	}
#endif
	return Status;
}
u32 XRFdc_SetTxatt(XRFdc *RFdcInstPtr, u32 Tile_Id, u32 Block_Id,
		uint32_t txatt_mdB) {
	uint32_t Status;
	uint32_t tx_att;
//	XRFdc_Mixer_Settings Mixer_Settings;
//	XRFdc_GetMixerSettings(RFdcInstPtr, XRFDC_DAC_TILE, Tile_Id, Block_Id,
//			&Mixer_Settings);
//	double freq = Mixer_Settings.Freq;
//	if (freq < 0)
//		freq = -freq;
//	if (freq <= 5000)
//		tx_att = freq * (-4.024) + 29267;
//	else
//		tx_att = 8000;
//	if (extern_pa == 0)
		tx_att = 0;
//	printf("tx_lo_freq=%fMHz,calib tx_att=%dmdB,", freq, tx_att);
	tx_att = tx_att + txatt_mdB;
//	if (tx_att >= 25e3)
//		tx_att = 25e3;
	tx_att = round(40500 / pow(10, ((double) tx_att / 1000) / 20));
	Status = XRFdc_SetDACVOP(RFdcInstPtr, Tile_Id, Block_Id, tx_att);
	printf("tile=%d,block=%d,XRFdc_SetDACVOP=%duA\n", Tile_Id, Block_Id,
			tx_att);
	return Status;
}
#if 0
u32 XRFdc_GetTxatt(XRFdc *RFdcInstPtr, u32 Tile_Id, u32 Block_Id,
		uint32_t *txatt_mdB) {
	uint32_t tx_att;
	XRFdc_Mixer_Settings Mixer_Settings;
	XRFdc_GetMixerSettings(RFdcInstPtr, XRFDC_DAC_TILE, Tile_Id, Block_Id,
			&Mixer_Settings);
	double freq = Mixer_Settings.Freq;
	if (freq < 0)
		freq = -freq;
	if (freq <= 5000)
		tx_att = freq * (-4.024) + 29267;
	else
		tx_att = 8000;
	if (extern_pa == 0)
		tx_att = 0;
	printf("tx_lo_freq=%fMHz,calib tx_att=%dmdB,", freq, tx_att);
	printf("tile=%d,block=%d,XRFdc_Get_txatt=%dmdB\n", Tile_Id, Block_Id,
			txatt_rfdc[Tile_Id][Block_Id]);
	if (tx_att > txatt_rfdc[Tile_Id][Block_Id])
		*txatt_mdB = 0;
	else
		*txatt_mdB = txatt_rfdc[Tile_Id][Block_Id] - tx_att;
	return 0;
}
#endif
void set_tx_attenuation(uint32_t txatt_mdB, char param_no) {
	u32 Tile_Id = param_no;		//get_Tile_Id(param_no);
	u32 Block_Id = 0;			//2 * get_Block_Id(param_no);
	u32 txatt_spi;
	u32 txatt_rfdc;
	u32 txatt_scale;
	if (txatt_mdB <= 31500) {
		txatt_spi = txatt_mdB;
		txatt_scale = 0;
		txatt_rfdc = 0;
	} else if (txatt_mdB <= 65500) {
		txatt_spi = 31500;
		txatt_scale = txatt_mdB - 31500;
		txatt_rfdc = 0;
	} else if (txatt_mdB <= 76000) {
		txatt_spi = 31500;
		txatt_scale = 34050;
		txatt_rfdc = txatt_mdB - 65500;
	} else {
		txatt_spi = 31500;
		txatt_scale = 34050;
		txatt_rfdc = 76000 - 65500;
	}
	txatt[Tile_Id] = txatt_spi + txatt_scale + txatt_rfdc;
	set_spi_txatt(1 << Tile_Id, txatt_spi);
	set_scale_txatt(Tile_Id, txatt_scale);
	XRFdc_SetTxatt(&RFdcInstPtr, Tile_Id, Block_Id, txatt_rfdc);
}
void get_tx_attenuation(uint32_t *txatt_mdB, char param_no) {
	u32 Tile_Id = param_no;//get_Tile_Id(param_no);
//	u32 Block_Id = 0;//2 * get_Block_Id(param_no);
//	XRFdc_GetTxatt(&RFdcInstPtr, Tile_Id, Block_Id, txatt_mdB);
	*txatt_mdB = txatt[Tile_Id];
}
void set_rx_rf_gain(uint32_t gain, char param_no) {
	u32 Tile_Id = param_no;//get_Tile_Id(param_no);
	u32 Block_Id = 0;//get_Block_Id(param_no);
	u32 rxatt_spi;
	u32 rxatt_rfdc;
	if (gain >= 58) {
		rxatt_spi = 0;
		rxatt_rfdc = 0;
	} else if (gain >= 27) {
		rxatt_spi = (58 - gain) * 1e3;
		rxatt_rfdc = 0;
	} else {
		rxatt_spi = 31000;
		rxatt_rfdc = 27 - gain;
	}
	SettingsPtr.Attenuation = rxatt_rfdc;
	SettingsPtr.DisableRTS = 1;
	rxgain[Tile_Id] = (31000 - rxatt_spi) / 1e3 + 27 - rxatt_rfdc;
	set_spi_rxatt(1 << Tile_Id, rxatt_spi);
	XRFdc_SetDSA(&RFdcInstPtr, Tile_Id, Block_Id, &SettingsPtr);
}
void get_rx_rf_gain(uint32_t *gain, char param_no) {
	u32 Tile_Id = param_no;//get_Tile_Id(param_no);
//	u32 Block_Id = 0;//get_Block_Id(param_no);
//	XRFdc_GetDSA(&RFdcInstPtr, Tile_Id, Block_Id, &SettingsPtr);
//	*gain = 27 - SettingsPtr.Attenuation;
//	printf("tile%d,block%d,rf_gain=%u\n", Tile_Id, Block_Id, *gain);
	*gain = rxgain[Tile_Id];
}
uint64_t get_tx_lo_freq(char param_no) {
	u32 Tile_Id = param_no;//get_Tile_Id(param_no);
	u32 Block_Id = 0;//2 * get_Block_Id(param_no);
	XRFdc_Mixer_Settings Mixer_Settings;
	XRFdc_GetMixerSettings(&RFdcInstPtr, XRFDC_DAC_TILE, Tile_Id, Block_Id,
			&Mixer_Settings);
	printf("tile%d,block%d,Mixer_Settings.Freq=%fMHz\n", Tile_Id, Block_Id,
			Mixer_Settings.Freq);
	if (Mixer_Settings.Freq > 0)
		cmd_inford = round(Mixer_Settings.Freq * 1e6);
	else
		cmd_inford = round(-Mixer_Settings.Freq * 1e6);
	printf("tile%d,block%d,rf_lo_freq=%ldHz\n", Tile_Id, Block_Id, cmd_inford);

	return cmd_inford;
}
void set_tx_lo_freq(uint64_t *param, char param_no) {
	uint32_t Id = param_no >> 1;
	if (param[0] <= 1e6)
		param[0] = 1e6;
	if (param[0] >= 7.125 * 1e9)
		param[0] = 7.125 * 1e9;
	Freq_set = (double) param[0] / 1e6;
	printf("Freq_set : %f\r\n", Freq_set);
	if (Freq_set < (FS_DAC[Id] / 1e6 / 4)) {
		nco_nyquist = 1;
		datapath = 2;
	} else if (Freq_set < (FS_DAC[Id] / 1e6 / 2)) {
		nco_nyquist = 1;
		datapath = 3;
	} else if (Freq_set < (FS_DAC[Id] / 1e6 / 4 * 3)) {
		nco_nyquist = 2;
		datapath = 3;
		Freq_set = -Freq_set;
	} else {
		nco_nyquist = 2;
		datapath = 2;
		Freq_set = -Freq_set;
	}
	printf("FS_DAC : %ld\r\n", FS_DAC[Id]);
	printf("Freq_set : %f\r\n", Freq_set);
	u32 Tile_Id = param_no;//get_Tile_Id(param_no);
	u32 Block_Id = 0;//2 * get_Block_Id(param_no);
	int Status;
	//for DAC setting
	Status = XRFdc_ChangeNCOFreq(&RFdcInstPtr, XRFDC_DAC_TILE, Tile_Id,
			Block_Id, Freq_set, nco_nyquist, datapath);
	if (Status != XST_SUCCESS)
		printf("Tile_Id=%d,Block_Id=%d,ChangeNCOFreq fail\n", Tile_Id,
				Block_Id);
	printf("Tile_DAC%d,freq_seted\n", Block_Id);
	Status = XRFdc_GetMixerSettings(&RFdcInstPtr, XRFDC_DAC_TILE, Tile_Id,
			Block_Id, &Mixer_Settings);
	printf("id_no%d,Block_Id%d,Mixer_Settings.Freq=%fMHz\n", Tile_Id, Block_Id,
			Mixer_Settings.Freq);
}
uint64_t get_rx_lo_freq(char param_no) {
	u32 Tile_Id = param_no;//get_Tile_Id(param_no);
	u32 Block_Id = 0;//get_Block_Id(param_no);
	XRFdc_GetMixerSettings(&RFdcInstPtr, XRFDC_ADC_TILE, Tile_Id, Block_Id,
			&Mixer_Settings);
	printf("tile%d,block%d,Mixer_Settings.Freq=%fMHz\n", Tile_Id, Block_Id,
			Mixer_Settings.Freq);
	if (Mixer_Settings.Freq > 0)
		cmd_inford = round(Mixer_Settings.Freq * 1e6);
	else
		cmd_inford = round(-Mixer_Settings.Freq * 1e6);
	printf("tile%d,block%d,rf_lo_freq=%ldHz\n", Tile_Id, Block_Id, cmd_inford);
	return cmd_inford;
}
void set_rx_lo_freq(uint64_t * param, char param_no) {
	uint32_t Id = param_no >> 1;
	if (param[0] <= 1e6)
		param[0] = 1e6;
	if (param[0] >= 7.125 * 1e9)
		param[0] = 7.125 * 1e9;
	Freq_set = (double) param[0] / 1e6;
	printf("Freq_set : %f\r\n", Freq_set);
	if (Freq_set * 1e6 < (FS_ADC[Id] / 2)) {
		nco_nyquist = 1;
		Freq_set = -Freq_set;
	} else {
		nco_nyquist = 2;
		Freq_set = Freq_set;
	}
	u32 Tile_Id = param_no;//get_Tile_Id(param_no);
	u32 Block_Id = 0;//get_Block_Id(param_no);
	int Status;
	Status = XRFdc_ChangeNCOFreq(&RFdcInstPtr, XRFDC_ADC_TILE, Tile_Id,
			Block_Id, Freq_set, nco_nyquist, 0);
	if (Status != XST_SUCCESS)
		printf("Tile_Id=%d,Block_Id=%d,XRFdc_ChangeNCOFreq fail\n", Tile_Id,
				Block_Id);
	Status = XRFdc_GetMixerSettings(&RFdcInstPtr, XRFDC_ADC_TILE, Tile_Id,
			Block_Id, &Mixer_Settings);
	if (Status != XST_SUCCESS)
		printf("Tile_Id=%d,Block_Id=%d,XRFdc_GetMixerSettings fail\n", Tile_Id,
				Block_Id);
	printf("ADC NCO frequency of Tile#%d Block%d is set to %f\n", Tile_Id,
			Block_Id, Mixer_Settings.Freq);
}
uint32_t set_DACNCOPhaseReset(char param_no) {
	u32 Status;
	u32 Tile_Id = param_no;//get_Tile_Id(param_no);
	u32 Block_Id = 0;//2 * get_Block_Id(param_no);
	Status = XRFdc_ResetNCOPhase(&RFdcInstPtr, XRFDC_DAC_TILE, Tile_Id,
			Block_Id);
	if (Status != XST_SUCCESS)
		printf("Reset Type=%d NCO Tile#%d block%d Phase_offset fail\n",
				XRFDC_DAC_TILE, Tile_Id, Block_Id);
	mdelay(1);
	return Status;
}
uint32_t set_ADCNCOPhaseReset(char param_no) {
	u32 Status;
	u32 Tile_Id = param_no;//get_Tile_Id(param_no);
	u32 Block_Id = 0;//get_Block_Id(param_no);
	Status = XRFdc_ResetNCOPhase(&RFdcInstPtr, XRFDC_ADC_TILE, Tile_Id,
			Block_Id);
	if (Status != XST_SUCCESS)
		printf("Reset Type=%d NCO Tile#%d block%d Phase_offset fail\n",
				XRFDC_ADC_TILE, Tile_Id, Block_Id);
	mdelay(1);
	return Status;
}
