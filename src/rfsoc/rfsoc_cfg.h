/*
 * rfsoc_configure.h
 *
 *  Created on: Mar 20, 2020
 *      Author: lym
 */

#ifndef SRC_RFSOC_RFSOC_CFG_H_
#define SRC_RFSOC_RFSOC_CFG_H_
#include "xrfdc.h"
void my_metal_default_log_handler(enum metal_log_level level,
		const char *format, ...);
int RFdcDcp_initial(XRFdc *RFdcInstPtr, u16 RFdcDeviceId);
int main_rf(void);
u32 XRFdc_ChangeNCOFreq(XRFdc *InstancePtr, u32 Type, u32 Tile_Id, u32 Block_Id,
		double Freq_set, u32 nco_nyquist, u32 datapath);
u32 XRFdc_ChangeNCOPhase(XRFdc *InstancePtr, u32 Type, u32 Tile_Id,
		u32 Block_Id, double Phase_offset);
u32 ChangeSampleFreq(XRFdc *RFdcInstPtr, uint32_t rf_id, uint32_t refclk,
		uint32_t sample_rate);
u32 qmc_settings(XRFdc *RFdcInstPtr, uint32_t rf_id, u32 type);
u32 change_baseSampleFreq(XRFdc *RFdcInstPtr, uint32_t rf_id,
		uint64_t sample_rate);
u32 XRFdc_SetTxatt(XRFdc *RFdcInstPtr, u32 Tile_Id, u32 Block_Id,
		uint32_t txatt_mdB);
u32 XRFdc_GetTxatt(XRFdc *RFdcInstPtr, u32 Tile_Id, u32 Block_Id,
		uint32_t *txatt_mdB);
void set_tx_attenuation(uint32_t txatt_mdB, char param_no);
void get_tx_attenuation(uint32_t *txatt_mdB, char param_no);
void set_rx_rf_gain(uint32_t gain, char param_no);
void get_rx_rf_gain(uint32_t *gain, char param_no);
uint64_t get_tx_lo_freq(char param_no);
void set_tx_lo_freq(uint64_t *param, char param_no);
uint64_t get_rx_lo_freq(char param_no);
void set_rx_lo_freq(uint64_t * param, char param_no);
uint32_t set_DACNCOPhaseReset(char param_no);
uint32_t set_ADCNCOPhaseReset(char param_no);
#endif /* SRC_RFSOC_RFSOC_CFG_H_ */
