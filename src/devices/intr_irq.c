#include <math.h>
#include "io_control.h"
#include "platform_drivers.h"
#include <stdio.h>
#include "xrfdc.h"
#include "rfsoc_cfg.h"
#include "spi_ctrl.h"
#include "xadc.h"
extern spi_device lmk04828_spi,ad5683_spi;
uint64_t cmd_inford;
uint32_t cmd_inford1;
uint8_t cmd_inford2;
int32_t cmd_inford3;
uint16_t cmd_inford4;

extern uint32_t axi_lite_addr;
extern uint32_t fpga_ver;
extern uint32_t sw_ver;
extern XRFdc RFdcInstPtr;
uint64_t lo_freq;
int same;
int Status;
extern uint64_t FS_ADC[2];
extern uint64_t FS_DAC[2];
extern uint32_t sample_rate[2];
int16_t iqcor1_cos;
int16_t iqcor1_sin;
int16_t iqcor2_cos;
int16_t iqcor2_sin;
double iqcor1;
double iqcor2;
uint32_t coef_tx[4] = { 0, 0, 0, 0 };
uint32_t coef_rx[4] = { 0, 0, 0, 0 };
uint64_t base_adc[] = { 5000e6, 4915.2e6, 4800e6, 4423.68e6, 4320e6, 3200e6,
		4000e6, 3000e6, 3932.16e6, 2880e6 };
uint32_t factor1[] = { 3, 4, 5, 6, 8, 10, 12, 16, 20, 24, 40 };
uint32_t factor4[] = { 32, 48, 64, 80, 96, 160 };
uint32_t factor16[] = { 128, 192, 256, 320, 384, 640 };
uint8_t coeff_en_tx=0;
uint8_t coeff_en_rx=0;
uint32_t dev_id=0;
uint32_t rf_id=0;
uint32_t sample_cnt;
int32_t sample_delta=1000;
float sample_step;
extern uint16_t auxdac;
extern uint16_t extern_pa;
extern uint32_t refclk_ext;
extern uint16_t div_vcxo;
extern uint16_t div_ref;
extern uint32_t refclk;
uint32_t ppsmode;
extern XRFdc_DSA_Settings SettingsPtr;
extern uint32_t ref_ext_en;
uint8_t val;
uint32_t ppsmode;
XRFdc_CoarseDelay_Settings CoarseDelay;
int intr_irq_proc(intr_cmd intr_cmd_param,fsm_status *fsm) {
	uint64_t cmd_infowr;
	uint8_t ad9361_id;
	uint8_t wr_rdn;
	uint8_t cmd_num;
	cmd_infowr = intr_cmd_param.cmd_infowr;
	if (intr_cmd_param.ad9361_id == 0)
		ad9361_id = 0;
	else
		ad9361_id = 1;
	wr_rdn = intr_cmd_param.wr_rdn;
	cmd_num = intr_cmd_param.cmd_num;
//	printf("ad9361_id=%d,wr_rdn=%d,cmd_num=%d,cmd_infowr=%ld\n",
//			intr_cmd_param.ad9361_id, wr_rdn, cmd_num, cmd_infowr);
	switch (cmd_num) {
	case 2:
		if (wr_rdn) {
			lo_freq = cmd_infowr;
			set_tx_lo_freq(&lo_freq, ad9361_id << 1);
			lo_freq = cmd_infowr;
			set_tx_lo_freq(&lo_freq, (ad9361_id << 1) + 1);
		}
		cmd_inford = get_tx_lo_freq(ad9361_id << 1);
		printf("id_no%d,rf_lo_freq=%ldHz\n", ad9361_id, cmd_inford);
		break;
	case 3:
		while (wr_rdn) {// && sample_rate[ad9361_id] != cmd_infowr
			same = 0;
			for (int i = 0; i < sizeof(factor16) / sizeof(factor16[0]); i++)
				if (cmd_infowr == (FS_ADC[ad9361_id] / factor16[i])) {
					sample_rate[ad9361_id] = (uint32_t) cmd_infowr;
					Status = ChangeSampleFreq(&RFdcInstPtr, ad9361_id, refclk,
							sample_rate[ad9361_id] * 16);
					if (ad9361_id == 0) {
						AXI_REG_WRITE(axi_lite_addr, 28 * 4, 15);//int_dec_value
						AXI_REG_WRITE(axi_lite_addr, 3 * 4, sample_rate[0]); //sample_1pps
						AXI_REG_WRITE(axi_lite_addr, 29 * 4,
								sample_rate[0] * 4); //clock_1pps
					} else {
						AXI_REG_WRITE(axi_lite_addr, 88 * 4, 15); //int_dec_value
						AXI_REG_WRITE(axi_lite_addr, 81 * 4, sample_rate[1]); //sample_1pps
					}
					mdelay(100);
					same = 1;
					break;
				}
			if (same == 1) {
				break;
			}
			for (int i = 0; i < sizeof(factor4) / sizeof(factor4[0]); i++)
				if (cmd_infowr == (FS_ADC[ad9361_id] / factor4[i])) {
					sample_rate[ad9361_id] = (uint32_t) cmd_infowr;
					Status = ChangeSampleFreq(&RFdcInstPtr, ad9361_id, refclk,
							sample_rate[ad9361_id] * 4);
					if (ad9361_id == 0) {
						AXI_REG_WRITE(axi_lite_addr, 28 * 4, 3);//int_dec_value
						AXI_REG_WRITE(axi_lite_addr, 3 * 4, sample_rate[0]); //sample_1pps
						AXI_REG_WRITE(axi_lite_addr, 29 * 4, sample_rate[0]); //clock_1pps
					} else {
						AXI_REG_WRITE(axi_lite_addr, 88 * 4, 3); //int_dec_value
						AXI_REG_WRITE(axi_lite_addr, 81 * 4, sample_rate[1]); //sample_1pps
					}
					mdelay(100);
					same = 1;
					break;
				}
			if (same == 1) {
				break;
			}
			for (int i = 0; i < sizeof(factor1) / sizeof(factor1[0]); i++)
				if (cmd_infowr == (FS_ADC[ad9361_id] / factor1[i])) {
					sample_rate[ad9361_id] = (uint32_t) cmd_infowr;
					Status = ChangeSampleFreq(&RFdcInstPtr, ad9361_id, refclk,
							(uint32_t) cmd_infowr);
					if (ad9361_id == 0) {
						AXI_REG_WRITE(axi_lite_addr, 28 * 4, 0);//int_dec_value
						AXI_REG_WRITE(axi_lite_addr, 3 * 4, sample_rate[0]); //sample_1pps
						AXI_REG_WRITE(axi_lite_addr, 29 * 4,
								sample_rate[0] / 4); //clock_1pps
					} else {
						AXI_REG_WRITE(axi_lite_addr, 88 * 4, 0); //int_dec_value
						AXI_REG_WRITE(axi_lite_addr, 81 * 4, sample_rate[1]); //sample_1pps
					}
					mdelay(100);
					same = 1;
					break;
				}
			if (same == 1) {
				break;
			}
			break;
		}
		cmd_inford = AXI_REG_READ(axi_lite_addr, 3 * 4);
		printf("bb_samp_freq=%luHz\n", cmd_inford);
		break;
	case 4:
		cmd_inford = AXI_REG_READ(axi_lite_addr, 3 * 4);
		printf("tx_rf_bandwidth=%luHz\n", cmd_inford);
		break;
	case 5:
		if (wr_rdn)
			set_tx_attenuation((uint32_t) cmd_infowr, ad9361_id << 1);
		get_tx_attenuation(&cmd_inford1, ad9361_id << 1);
		cmd_inford = cmd_inford1;
		printf("id_no%d,get tx_att1=%ldmdB\n", ad9361_id, cmd_inford);
		break;
	case 6:
		if (wr_rdn)
			set_tx_attenuation((uint32_t) cmd_infowr, (ad9361_id << 1) + 1);
		get_tx_attenuation(&cmd_inford1, (ad9361_id << 1) + 1);
		cmd_inford = cmd_inford1;
		printf("id_no%d,get tx_att2=%ldmdB\n", ad9361_id, cmd_inford);
		break;
	case 8:
		if (wr_rdn) {
			lo_freq = cmd_infowr;
			set_rx_lo_freq(&lo_freq, ad9361_id << 1);
			lo_freq = cmd_infowr;
			set_rx_lo_freq(&lo_freq, (ad9361_id << 1) + 1);
		}
		cmd_inford = get_rx_lo_freq(ad9361_id << 1);
		printf("id_no%d,rf_lo_freq=%ldHz\n", ad9361_id, cmd_inford);
		break;
	case 9:
		cmd_inford = AXI_REG_READ(axi_lite_addr, 3 * 4);
		printf("id_no%d,rx_rf_bandwidth=%luHz\n", ad9361_id, cmd_inford);
		break;
	case 10:
		cmd_inford = 0;
		printf("id_no%d,rx1_gain_control_mode=Manual\n", ad9361_id);
		break;
	case 11:
		cmd_inford = 0;
		printf("id_no%d,rx2_gain_control_mode=Manual\n", ad9361_id);
		break;
	case 12:
		if (wr_rdn)
			set_rx_rf_gain((uint32_t) cmd_infowr, ad9361_id << 1);
		get_rx_rf_gain(&cmd_inford1, ad9361_id << 1);
		cmd_inford = cmd_inford1;
		printf("id_no%d,rx1_rf_gain=%lu\n", ad9361_id, cmd_inford);
		break;
	case 13:
		if (wr_rdn)
			set_rx_rf_gain((uint32_t) cmd_infowr, (ad9361_id << 1) + 1);
		get_rx_rf_gain(&cmd_inford1, (ad9361_id << 1) + 1);
		cmd_inford = cmd_inford1;
		printf("id_no%d,rx2_rf_gain=%lu\n", ad9361_id, cmd_inford);
		break;
	case 14:
		cmd_inford = 1;
		printf("id_no%d,rx_fir_en=%ld\n", ad9361_id, cmd_inford);
		break;
	case 15:
		if (wr_rdn)
			AXI_REG_WRITE(axi_lite_addr, 27 * 4, cmd_infowr); 	//rx_ramp
		cmd_inford = AXI_REG_READ(axi_lite_addr, 27 * 4);
		//printf("id_no%d,tx_lo_int_ext=%lld\n", ad9361_id, cmd_inford);
		printf("rx_ramp=%ld\n", cmd_inford);
//		printf("id_no%d,tx_lo_int_ext=%ld\n", ad9361_id, cmd_inford);
		break;
	case 17:
		if (wr_rdn) {
			refclk_ext = (uint32_t) cmd_infowr;
			val = lmk04828_calc_gcd(refclk_ext, &div_vcxo, &div_ref);
		}
		cmd_inford = val;
		printf("yunsdr_set_ext_refin_freq,status=%d\n", val);
		break;
	case 18:
		if (wr_rdn && ad9361_id == 0) {
			sample_delta = 1000;
			uint32_t ts_20ns = ceil(
					(20 * (uint64_t) sample_rate[ad9361_id] / 4) / 1e9);
			ppsmode = AXI_REG_READ(axi_lite_addr, 2 * 4);
			AXI_REG_WRITE(axi_lite_addr, 2 * 4, cmd_infowr);	//PPS mode
			mdelay(2000);
			while (sample_delta > ts_20ns) {
				sample_cnt = AXI_REG_READ(axi_lite_addr, 14 * 4);
				sample_delta = sample_cnt - sample_rate[ad9361_id] / 4;
				printf("auxdac=%d,sample_cnt=%d,sample_delta=%d\n", auxdac,
						sample_cnt, sample_delta);
				if (abs(sample_delta) <= ts_20ns)
					break;
				auxdac = auxdac + 10;
				if (ref_ext_en != 3)
					auxdac = auxdac_update_register(&ad5683_spi, auxdac);
				else
					auxdac = lmk04828_update_man_dac(&lmk04828_spi, auxdac);
				mdelay(3000);
				sample_cnt = AXI_REG_READ(axi_lite_addr, 14 * 4);
				sample_delta = sample_cnt - sample_rate[ad9361_id] / 4
						- sample_delta;
				printf("auxdac=%d,sample_cnt=%d,sample_delta_step=%d\n", auxdac,
						sample_cnt, sample_delta);
				sample_step = (float) sample_delta / 10;
				sample_delta = round(
						(int32_t) (sample_cnt - sample_rate[ad9361_id] / 4)
								/ sample_step);
				auxdac = auxdac - sample_delta;
				if (ref_ext_en != 3)
					auxdac = auxdac_update_register(&ad5683_spi, auxdac);
				else
					auxdac = lmk04828_update_man_dac(&lmk04828_spi, auxdac);
				mdelay(3000);
				sample_cnt = AXI_REG_READ(axi_lite_addr, 14 * 4);
				sample_delta = sample_cnt - sample_rate[ad9361_id] / 4;
				sample_delta = abs(sample_delta);
				printf("auxdac=%d,sample_cnt=%d,abs_sample_delta=%d\n", auxdac,
						sample_cnt, sample_delta);
			}
#if 1
			uint8_t iicdata[2];
			iicdata[0] = auxdac & 0xff;
			iicdata[1] = auxdac >> 8;
			for (int i = 0; i < sizeof(iicdata); i++) {
				val = i2c_reg_write(0x50, i, iicdata[i]);
				iicdata[i] = 0;
				mdelay(10);
			}
			for (int i = 0; i < sizeof(iicdata); i++) {
				val = i2c_reg_read(0x50, i, &iicdata[i]);
				mdelay(10);
			}
			if (val == 0) {
				auxdac = iicdata[0] | (iicdata[1] << 8);
				printf("auxdac read=%d\n", auxdac);
			} else
				printf("auxdac read=%d,failed\n", auxdac);
#endif
			AXI_REG_WRITE(axi_lite_addr, 2 * 4, ppsmode);	//PPS mode
		}
		ppsmode = AXI_REG_READ(axi_lite_addr, 2 * 4);
		printf("ppsmode=%d\n", ppsmode);
		cmd_inford = ppsmode;
		break;
	case 19:
		if (wr_rdn) {
			gpio_set_value(TRX_SW + (ad9361_id << 1), (int) cmd_infowr);
		}
		cmd_inford = cmd_infowr;
		printf("TRX_SW=%d(TDD:0=RX,1=TX)\n", (uint8_t) cmd_inford);
		break;
	case 20:
		if (wr_rdn && ad9361_id == 0 && ((cmd_infowr & 0x3) != ref_ext_en)) {
			ref_ext_en = cmd_infowr & 0x3;
			if (ref_ext_en == 0) {
				gpio_set_value(TCXO_SW, 1);
				spi_write24(&lmk04828_spi, 0x015700);	//ocxo 10MHz
				spi_write24(&lmk04828_spi, 0x015828);	//10/0.25=40
				spi_write24(&lmk04828_spi, 0x015901);	//vcxo 96MHz
				spi_write24(&lmk04828_spi, 0x015A80);	//96/0.25=384
				gpio_set_value(LMK_REF_SELECT0, 0);		//CLKIN2 OCXO
				gpio_set_value(LMK_REF_SELECT1, 1);
			} else if (ref_ext_en == 1) {
				gpio_set_value(TCXO_SW, 0);
				spi_write24(&lmk04828_spi, 0x015501);	//sata clkin 96MHz
				spi_write24(&lmk04828_spi, 0x015680);	//96/0.25=384
				spi_write24(&lmk04828_spi, 0x015901);	//vcxo 96MHz
				spi_write24(&lmk04828_spi, 0x015A80);	//96/0.25=384
				gpio_set_value(LMK_REF_SELECT0, 1);		//CLKIN1 EXTERNAL
				gpio_set_value(LMK_REF_SELECT1, 0);
			} else if (ref_ext_en == 2) {
				gpio_set_value(TCXO_SW, 0);
				lmk04828_update_clkin0(&lmk04828_spi, div_vcxo, div_ref);
				gpio_set_value(LMK_REF_SELECT0, 0); 	//CLKIN0 EXTERNAL
				gpio_set_value(LMK_REF_SELECT1, 0);
			}
			lmk04828_holdover_en(&lmk04828_spi, 0);
			int32_t lock_pll1 = -1;
			int32_t lock_pll2 = -1;
			uint32_t pll_cyc = 400;
			while (lock_pll1 != 1 || lock_pll2 != 1) { 	//
				lock_pll1 = lmk04828_spi_read(&lmk04828_spi, 0x182) >> 1 & 0x1;
				lock_pll2 = lmk04828_spi_read(&lmk04828_spi, 0x183) >> 1 & 0x1;
				pll_cyc--;
				mdelay(10);
				if (pll_cyc == 200 && lock_pll1 == 0) {
					printf("Change to internal ocxo\n");
					gpio_set_value(TCXO_SW, 1);
					spi_write24(&lmk04828_spi, 0x015700);	//ocxo 10MHz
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
					auxdac = lmk04828_update_man_dac(&lmk04828_spi, 1600);
					ref_ext_en = 3;
					break;
				}
			}
			printf("cyc=%d,read from rf1_lmk04828 pll1_lock=0x%x\n", pll_cyc,
					lock_pll1);
			printf("cyc=%d,read from rf1_lmk04828 pll2_lock=0x%x\n", pll_cyc,
					lock_pll2);
			gpio_set_value(LMK_SYNC, 0);
			mdelay(1);
			gpio_set_value(LMK_SYNC, 1);
			mdelay(1);
			gpio_set_value(LMK_SYNC, 0);
			lmk04828_update_sysref_pulse(&lmk04828_spi);
			gpio_set_value(LMK_SYNC, 0);
			lmk04828_set_sysref_shots(&lmk04828_spi, 0);
		}
		cmd_inford = ref_ext_en;
		if (ref_ext_en == 0)
			printf("REF_SELECT=VCTCXO internal clkin2\n");
		else if (ref_ext_en == 1)
			printf("REF_SELECT=SATA external clkin1\n");
		else if (ref_ext_en == 2)
			printf("REF_SELECT=JA1 external clkin0\n");
		else if (ref_ext_en == 3)
			printf("Warning:REF_SELECT=VCXO clock!!!\n");
		break;
	case 22:
		if (wr_rdn && ad9361_id == 0)
			AXI_REG_WRITE(axi_lite_addr, 2 * 4, (uint32_t ) cmd_infowr); //PPS mode
		cmd_inford = AXI_REG_READ(axi_lite_addr, 2 * 4);
		printf(
				"PPS mode=%d(0=internal logic gen pps;1=internal pps;2=external pps)\n",
				(uint8_t) cmd_inford);
		break;
	case 23:
		if (wr_rdn) {
			AXI_REG_WRITE(axi_lite_addr, ad9361_id == 0 ? 1 * 4 : 80 * 4,
					(uint32_t ) cmd_infowr); //mtime_start
			if ((cmd_infowr & 0x1) == 0) {
				cmd_inford1 = AXI_REG_READ(axi_lite_addr,
						ad9361_id == 0 ? 4 * 4 : 82 * 4); //rx_chan_en
//				AXI_REG_WRITE(axi_lite_addr, ad9361_id == 0 ? 4 * 4 : 82 * 4,
//						0); //rx_chan_en
//				AXI_REG_WRITE(axi_lite_addr, ad9361_id == 0 ? 7 * 4 : 84 * 4,
//						0); //rx_reset
//				mdelay(1);
//				AXI_REG_WRITE(axi_lite_addr, ad9361_id == 0 ? 4 * 4 : 82 * 4,
//						cmd_inford1); //rx_chan_en
//				AXI_REG_WRITE(axi_lite_addr, ad9361_id == 0 ? 7 * 4 : 84 * 4,
//						1); //rx_reset
				printf("id_no%d,mtime_start=0,rx_chan_en=%x\n",ad9361_id, cmd_inford1);
			}
		}
		cmd_inford = AXI_REG_READ(axi_lite_addr,
				ad9361_id == 0 ? 1 * 4 : 80 * 4);
		printf("id_no%d,mtime_start=%d\n", ad9361_id, (uint8_t) cmd_inford);
		break;
	case 24:
		if (wr_rdn) {
			if (AXI_REG_READ(axi_lite_addr, 51 * 4) == 3 && cmd_infowr == 0) {
				AXI_REG_WRITE(axi_lite_addr, 51 * 4, 1); //STOP PRE
				mdelay(10);
				printf("yunsdr_tx_cyclic_enable stop\n");
				AXI_REG_WRITE(axi_lite_addr, 51 * 4, 0); //STOP
				AXI_REG_WRITE(axi_lite_addr, 10 * 4, 0); //tx_reset
				AXI_REG_WRITE(axi_lite_addr, 67 * 4, 0); //tx_reset2
				mdelay(1);
				AXI_REG_WRITE(axi_lite_addr, 10 * 4, 1); //tx_reset
				AXI_REG_WRITE(axi_lite_addr, 67 * 4, 1); //tx_reset2
			} else if (cmd_infowr == 0) {
				AXI_REG_WRITE(axi_lite_addr, 51 * 4, 0); //STOP
				AXI_REG_WRITE(axi_lite_addr, 10 * 4, 0); //tx_reset
				AXI_REG_WRITE(axi_lite_addr, 67 * 4, 0); //tx_reset2
				mdelay(1);
				AXI_REG_WRITE(axi_lite_addr, 10 * 4, 1); //tx_reset
				AXI_REG_WRITE(axi_lite_addr, 67 * 4, 1); //tx_reset2
			} else
				AXI_REG_WRITE(axi_lite_addr, 51 * 4, (uint32_t ) cmd_infowr); //tx_cyclic
		}
		cmd_inford = AXI_REG_READ(axi_lite_addr, 51 * 4);
		printf("yunsdr_tx_cyclic_enable=%d\n", (uint8_t) cmd_inford);
		break;
	case 25:
		if (wr_rdn && ad9361_id ==0) {
			if (ref_ext_en != 3)
				auxdac = auxdac_update_register(&ad5683_spi,
						(uint32_t) cmd_infowr);
			else
				auxdac = lmk04828_update_man_dac(&lmk04828_spi, (uint16_t) cmd_infowr);
		}
		cmd_inford = auxdac;
		printf("auxdac1_value=%d\n", (uint16_t) cmd_inford);
		break;
	case 26:
		if (wr_rdn) {
			extern_pa = cmd_infowr & 0x1;
			for (int i = 0; i < 4; i++) {
				set_tx_attenuation(25e3, i);
				printf("ch=%d,XRFdc_SetTxatt,Status=%dmdB\n", i, Status);
				}
		}
		cmd_inford = extern_pa;
		printf("extern_pa=%d\n", (uint8_t) cmd_inford);
		break;
	case 27:
		if (wr_rdn) {
			gpio_set_value(FDDTDD_SW + (ad9361_id << 1), (int) cmd_infowr);
		}
		cmd_inford = cmd_infowr;
		printf("FDD_TDD_SEL=%d(1=FDD;0=TDD RX SMA disable)\n", (uint8_t) cmd_inford);
		break;
	case 28:
		if (ad9361_id == 0)
			cmd_inford = (uint64_t) AXI_REG_READ(axi_lite_addr, 17 * 4)
					<< 32| AXI_REG_READ(axi_lite_addr, 16 * 4);
		else
			cmd_inford = (uint64_t) AXI_REG_READ(axi_lite_addr, 92 * 4)
					<< 32| AXI_REG_READ(axi_lite_addr, 91 * 4);
		//printf("mtime=%llu\n", cmd_inford);
		break;
	case 29:
		cmd_inford1 = AXI_REG_READ(axi_lite_addr, (18 + ad9361_id * 2) * 4);
		printf("tx%d overtime cycls=%d\n", ad9361_id * 2, cmd_inford1);
		cmd_inford = AXI_REG_READ(axi_lite_addr, (18 + ad9361_id * 2 + 1) * 4);
		printf("tx%d overtime cycls=%d\n", ad9361_id * 2 + 1, (uint32_t) cmd_inford);
		cmd_inford = cmd_inford << 32 | cmd_inford1;
		break;
	case 31:
		cmd_inford1 = AXI_REG_READ(axi_lite_addr, (32 + ad9361_id * 2) * 4);
		printf("tx%d underflow cycls=%d\n", ad9361_id * 2, cmd_inford1);
		cmd_inford = AXI_REG_READ(axi_lite_addr, (32 + ad9361_id * 2 + 1) * 4);
		printf("tx%d underflow cycls=%d\n", ad9361_id * 2 + 1, (uint32_t) cmd_inford);
		cmd_inford = cmd_inford << 32 | cmd_inford1;
		break;
	case 32:
		cmd_inford = AXI_REG_READ(axi_lite_addr, (36 + ad9361_id) * 4);
		printf("rx%d overflow cycls=%d\n", ad9361_id * 2, (uint32_t) cmd_inford);
		cmd_inford = AXI_REG_READ(axi_lite_addr, (36 + ad9361_id ) * 4);
		printf("rx%d overflow cycls=%d\n", ad9361_id * 2 + 1, (uint32_t) cmd_inford);
		cmd_inford = cmd_inford << 32 | cmd_inford1;
		break;
	case 33:
		cmd_inford1 = AXI_REG_READ(axi_lite_addr, (40 + ad9361_id * 2) * 4);
		printf("tx%d fifo_rdcnt cycls=%d\n", ad9361_id * 2, cmd_inford1);
		cmd_inford = AXI_REG_READ(axi_lite_addr, (40 + ad9361_id * 2 + 1) * 4);
		printf("tx%d fifo_rdcnt cycls=%d\n", ad9361_id * 2 + 1, (uint32_t) cmd_inford);
		cmd_inford = cmd_inford << 32 | cmd_inford1;
		break;
	case 34:
		cmd_inford = AXI_REG_READ(axi_lite_addr, (44 + ad9361_id) * 4);
		printf("rx%d fifo_rdcnt cycls=%d\n", ad9361_id * 2, (uint32_t) cmd_inford);
		cmd_inford = AXI_REG_READ(axi_lite_addr, (44 + ad9361_id) * 4);
		printf("rx%d fifo_rdcnt cycls=%d\n", ad9361_id * 2 + 1, (uint32_t) cmd_inford);
		cmd_inford = cmd_inford << 32 | cmd_inford1;
		break;
	case 35:
		if (wr_rdn) {
			printf("cmd_infowr=0x%016lx\n", cmd_infowr);
			iqcor1_cos = cmd_infowr & 0xFFFF;
			iqcor1_sin = (cmd_infowr >> 16) & 0xFFFF;
			iqcor2_cos = (cmd_infowr >> 32) & 0xFFFF;
			iqcor2_sin = (cmd_infowr >> 48) & 0xFFFF;
			if (iqcor1_cos != 0 || iqcor1_sin != 0) {
				coef_rx[ad9361_id * 2] = cmd_infowr & 0xFFFFFFFF;
				iqcor1 = acos((double) iqcor1_cos / 16384) * 180 / M_PI;
				if (iqcor1_cos < 0 && iqcor1_sin < 0) //3 quadrant
					iqcor1 = -iqcor1;
				if (iqcor1_cos >= 0 && iqcor1_sin < 0) //4 quadrant
					iqcor1 = -iqcor1;
//				iqcor1 = -iqcor1;
				Status = XRFdc_ChangeNCOPhase(&RFdcInstPtr, XRFDC_ADC_TILE,
						ad9361_id * 2, 0, iqcor1);
				coeff_en_rx = coeff_en_rx | (0x1 << (ad9361_id * 2));
				printf("coeff_en_rx =%d\n", coeff_en_rx);
				printf("rx%d phase offset =%f\n", ad9361_id * 2, iqcor1);
			}
			if (iqcor2_cos != 0 || iqcor2_sin != 0) {
				coef_rx[ad9361_id * 2 + 1] = (cmd_infowr >> 32) & 0xFFFFFFFF;
				iqcor2 = acos((double) iqcor2_cos / 16384) * 180 / M_PI;
				if (iqcor2_cos < 0 && iqcor2_sin < 0) //3 quadrant
					iqcor2 = -iqcor2;
				if (iqcor2_cos >= 0 && iqcor2_sin < 0) //4 quadrant
					iqcor2 = -iqcor2;
//				iqcor2 = -iqcor2;
				Status = XRFdc_ChangeNCOPhase(&RFdcInstPtr, XRFDC_ADC_TILE,
						ad9361_id * 2 + 1, 0, iqcor2);
				coeff_en_rx = coeff_en_rx | (0x1 << (ad9361_id * 2 + 1));
				printf("coeff_en_rx =%d\n", coeff_en_rx);
				printf("rx%d phase offset =%f\n", ad9361_id * 2 + 1, iqcor2);
			}
		}
		cmd_inford = (uint64_t) coef_rx[ad9361_id * 2 + 1] << 32;
		cmd_inford = coef_rx[ad9361_id * 2] | cmd_inford;
		printf("id_no%d,coef_rx =0x%016lx\n", ad9361_id, cmd_inford);
		break;
	case 38:
		cmd_inford = AXI_REG_READ(axi_lite_addr, 101 * 4)
				| ((uint64_t) AXI_REG_READ(axi_lite_addr, 102 * 4)) << 32;
		printf("The time value is %lx\n", cmd_inford);
		break;
	case 39:
		cmd_inford = AXI_REG_READ(axi_lite_addr, 105 * 4);
		printf("The longitude value is %lx\n", cmd_inford);
		break;
	case 40:
		cmd_inford = AXI_REG_READ(axi_lite_addr, 103 * 4);
		printf("The latitude value is %lx\n", cmd_inford);
		break;
	case 41:
		cmd_inford = AXI_REG_READ(axi_lite_addr, 107 * 4);
		printf("The altitude value is %lx\n", cmd_inford);
		break;
	case 42:
		cmd_inford = AXI_REG_READ(axi_lite_addr, 109 * 4);
		printf("The status value is %lx\n", cmd_inford);
		break;
	case 43:
		if (wr_rdn) {
			if ((uint32_t) cmd_infowr >= 16)
				dev_id = 1;
			if (dev_id == rf_id) {
				cmd_infowr = cmd_infowr >> (dev_id * 4) & 0x3;
				AXI_REG_WRITE(axi_lite_addr, ad9361_id == 0 ? 4 * 4 : 82 * 4,
						(uint32_t ) cmd_infowr); //rx_chan_en
				AXI_REG_WRITE(axi_lite_addr, 5 * 4, 0); //mod_index
				AXI_REG_WRITE(axi_lite_addr, ad9361_id == 0 ? 7 * 4 : 84 * 4,
						cmd_infowr != 0); 	//rx_reset
			}
		}
		cmd_inford = AXI_REG_READ(axi_lite_addr,
				ad9361_id == 0 ? 4 * 4 : 82 * 4);
		printf("id_no%d, yunsdr_set_rx_chan_en=%d\n", ad9361_id,
				(uint8_t) cmd_inford);
		break;
	case 44:
		if (wr_rdn)
			AXI_REG_WRITE(axi_lite_addr, ad9361_id == 0 ? 6 * 4 : 83 * 4,
					(uint32_t ) cmd_infowr); //rx_length
		cmd_inford = AXI_REG_READ(axi_lite_addr,
				ad9361_id == 0 ? 6 * 4 : 83 * 4);
		printf("id_no%d, yunsdr_set_rx_length=%d\n", ad9361_id,
				(uint32_t) cmd_inford);
		break;
	case 45:
		if (wr_rdn)
			AXI_REG_WRITE(axi_lite_addr, 11 * 4, (uint32_t ) cmd_infowr); //rx_nots
		cmd_inford = AXI_REG_READ(axi_lite_addr, 11 * 4);
		printf("yunsdr_set_disable_rx_timestamp=%d\n", (uint32_t) cmd_inford);
		break;
	case 62:
		if (wr_rdn) {
			if (cmd_infowr == 1 || cmd_infowr == 2)
				cmd_inford1 = qmc_settings(&RFdcInstPtr, ad9361_id,
						(uint32_t) cmd_infowr);
		}
		cmd_inford = 0;
		printf("qmc_settings\n");
		break;
	case 63:
		if (wr_rdn) {
			for (int i = 0; i < sizeof(base_adc) / sizeof(base_adc[0]); i++)
				if (cmd_infowr == base_adc[i]) {
					change_baseSampleFreq(&RFdcInstPtr, ad9361_id, base_adc[i]);
					printf("DAC converter samplerate=%ldHz\n",
							FS_DAC[ad9361_id]);
					printf("ADC converter samplerate=%ldHz\n",
							FS_ADC[ad9361_id]);
					break;
				}
		}
		cmd_inford = FS_ADC[ad9361_id];
		printf("change_baseSampleFreq\n");
		break;
	case 64:
		if (wr_rdn)
			AXI_REG_WRITE(axi_lite_addr, 61 * 4, (uint32_t ) cmd_infowr); //trxsw_enable
		cmd_inford = AXI_REG_READ(axi_lite_addr, 61 * 4);
		printf("yunsdr_set_trxsw_fpga_enable=%d\n", (uint8_t) cmd_inford);
		break;
	case 65:
		if (wr_rdn)
			AXI_REG_WRITE(axi_lite_addr, ad9361_id == 0 ? 52 * 4 : 85 * 4,
					(uint32_t ) cmd_infowr); //tx_on_delay
		cmd_inford = AXI_REG_READ(axi_lite_addr,
				ad9361_id == 0 ? 52 * 4 : 85 * 4);
		printf("id_no%d, yunsdr_set_tx_on_ahead=%d\n", ad9361_id,
				(uint32_t) cmd_inford);
		break;
	case 66:
		if (wr_rdn)
			AXI_REG_WRITE(axi_lite_addr, ad9361_id == 0 ? 60 * 4 : 86 * 4,
					(uint32_t ) cmd_infowr); //tx_off_delay
		cmd_inford = AXI_REG_READ(axi_lite_addr,
				ad9361_id == 0 ? 60 * 4 : 86 * 4);
		printf("id_no%d, yunsdr_set_tx_off_delay=%d\n", ad9361_id,
				(uint32_t) cmd_inford);
		break;
	case 70:
		if (wr_rdn) {
			uint32_t rxfifo_pfull = (uint32_t) cmd_infowr;
			if (rxfifo_pfull >= 1023 * 1024 * 1024)
				rxfifo_pfull = 1023 * 1024 * 1024;
			else if (rxfifo_pfull < 30000)
				rxfifo_pfull = 30000;
			AXI_REG_WRITE(axi_lite_addr, ad9361_id == 0 ? 48 * 4 : 69 * 4,
					rxfifo_pfull); 	//rxfifo_pfull
		}
		cmd_inford = AXI_REG_READ(axi_lite_addr, 48 * 4);
		printf("rx buffer depth=%d\n", (uint32_t) cmd_inford);
		break;
	case 71:
		cmd_inford = FS_ADC[ad9361_id]/factor16[5];
		printf("min bb_samp_freq=%luHz\n", cmd_inford);
		break;
	case 72:
		cmd_inford = FS_ADC[ad9361_id]/factor1[0];
		printf("max bb_samp_freq=%luHz\n", cmd_inford);
		break;
	case 73:
		cmd_inford = 1e6;
		printf("min rf_lo_freq %luHz\n", cmd_inford);
		break;
	case 74:
		cmd_inford = 7125e6;
		printf("max rf_lo_freq %luHz\n", cmd_inford);
		break;
	case 75:
		cmd_inford = 1e6;
		printf("min rf_lo_freq %luHz\n", cmd_inford);
		break;
	case 76:
		cmd_inford = 7125e6;
		printf("max rf_lo_freq %luHz\n", cmd_inford);
		break;
	case 77:
		cmd_inford = 0;
		printf("min tx_tx_att %lumdB\n", cmd_inford);
		break;
	case 78:
		cmd_inford = 76e3;
		printf("max tx_tx_att %lumdB\n", cmd_inford);
		break;
	case 79:
		cmd_inford = 0;
		printf("min rx_rf_gain %ludB\n", cmd_inford);
		break;
	case 80:
		cmd_inford = 58;
		printf("max rx_rf_gain %ludB\n", cmd_inford);
		break;
	case 81:
		xadc_read_temp(&cmd_inford4);
		cmd_inford = cmd_inford4;
		printf("rf%d temp=%d,\n", ad9361_id, cmd_inford4);
		break;
	case 82:
		if (wr_rdn) {
			AXI_REG_WRITE(axi_lite_addr, 93 * 4,
					(((uint32_t ) cmd_infowr) & 0x3f) | 0x1600);
			udelay(100);
			AXI_REG_WRITE(axi_lite_addr, 94 * 4, 1);
			udelay(100);
			AXI_REG_WRITE(axi_lite_addr, 94 * 4, 0);
			AXI_REG_WRITE(axi_lite_addr, 93 * 4,
					(((uint32_t ) cmd_infowr) & 0x3f) | 0x1e00);
			udelay(100);
			AXI_REG_WRITE(axi_lite_addr, 94 * 4, 1);
			udelay(100);
			AXI_REG_WRITE(axi_lite_addr, 94 * 4, 0);
		}
		cmd_inford = AXI_REG_READ(axi_lite_addr, 93 * 4);
		break;
	case 83:
		if (wr_rdn) {
			AXI_REG_WRITE(axi_lite_addr, 93 * 4,
					(((uint32_t ) cmd_infowr) & 0x3f) | 0x1500);
			udelay(100);
			AXI_REG_WRITE(axi_lite_addr, 94 * 4, 1);
			udelay(100);
			AXI_REG_WRITE(axi_lite_addr, 94 * 4, 0);
			AXI_REG_WRITE(axi_lite_addr, 93 * 4,
					(((uint32_t ) cmd_infowr) & 0x3f) | 0x1c00);
			udelay(100);
			AXI_REG_WRITE(axi_lite_addr, 94 * 4, 1);
			udelay(100);
			AXI_REG_WRITE(axi_lite_addr, 94 * 4, 0);
		}
		cmd_inford = AXI_REG_READ(axi_lite_addr, 93 * 4);
		break;
	case 100:
		cmd_inford = AXI_REG_READ(axi_lite_addr, 98 * 4);
		printf("The FPGA firmware version=0x%08lx\n", cmd_inford);
		break;
	case 101:
		cmd_inford = AXI_REG_READ(axi_lite_addr, 98 * 4);
		printf("The Software firmware version=0x%08lx\n", cmd_inford);
		break;
	case 102:
		cmd_inford = 8402;//AXI_REG_READ(axi_lite_addr, 0);
		cmd_inford = cmd_inford | (0x2 << 16);
		printf("The SDR model is %d,ch=%d\n", (uint16_t) cmd_inford,
				(uint16_t) (cmd_inford >> 16 & 0xF));
		break;
	case 103:
		cmd_inford = 2;
		printf("The max RF channel is %lu\n", cmd_inford);
		break;
	case 128:
		cmd_inford = 0;
		printf("ACC card version=0x%lx\n", cmd_inford);
		break;
	case 129:
		cmd_inford = 1;
		printf("The num of devices=%ld\n", cmd_inford);
		break;
	case 130:
		cmd_inford = AXI_REG_READ(axi_lite_addr, 79 * 4);
		printf("PCIE width=%d,rate=%d\n", (uint16_t) (cmd_inford >> 16 & 0xf),
				(uint16_t) (cmd_inford & 0x7));
		break;
	case 131:
		cmd_inford = AXI_REG_READ(axi_lite_addr, 98 * 4);
		printf("ACC card firmware coding date=%lx\n", cmd_inford);
		break;
	case 200:
		if (wr_rdn) {
			printf("**************************************************\n");
			printf("*************Base board  lmk inital **************\n");
			printf("**************************************************\n");
			change_baseSampleFreq(&RFdcInstPtr, ad9361_id, 4915.2e6);
			printf("DAC converter samplerate=%ldHz\n", FS_DAC[ad9361_id]);
			printf("ADC converter samplerate=%ldHz\n", FS_ADC[ad9361_id]);
		} else {
			printf("**************************************************\n");
			printf("***********Base board  lmk inital get*************\n");
			printf("**************************************************\n");
		}
		cmd_inford = 0;
		break;
	case 201:
		gpio_set_value(LMK_SYNC, 0);
		mdelay(10);
		gpio_set_value(LMK_SYNC, 1);
		mdelay(10);
		gpio_set_value(LMK_SYNC, 0);
		printf("LMK SYNC!\n");
		break;
	case 202:
		if (wr_rdn) {
			printf("**************************************************\n");
			printf("*****************RF initial setup*****************\n");
			printf("**************************************************\n");
			Status = ChangeSampleFreq(&RFdcInstPtr, ad9361_id, refclk,
					sample_rate[ad9361_id]);
			if (ad9361_id == 0) {
				AXI_REG_WRITE(axi_lite_addr, 28 * 4, 0); 	//int_dec_value
				AXI_REG_WRITE(axi_lite_addr, 3 * 4, sample_rate[0]); //sample_1pps
				AXI_REG_WRITE(axi_lite_addr, 29 * 4, sample_rate[0] / 4); //clock_1pps
			} else {
				AXI_REG_WRITE(axi_lite_addr, 88 * 4, 0); 	//int_dec_value
				AXI_REG_WRITE(axi_lite_addr, 81 * 4, sample_rate[1]); //sample_1pps
			}
		} else {
			printf("**************************************************\n");
			printf("***************RF initial setup get***************\n");
			printf("**************************************************\n");
		}
		cmd_inford = 0;
		break;
	case 209:
		if (wr_rdn)
			AXI_REG_WRITE(axi_lite_addr, 62 * 4, (uint32_t )cmd_infowr); //freeze
		cmd_inford = AXI_REG_READ(axi_lite_addr, 62 * 4);
		printf("ADC_freeze=0x%01x\n", (uint32_t) cmd_inford);
		break;
	default:
		cmd_inford = cmd_infowr;
		printf("id=%d,wr_rdn=%d,cmd_num=%d\n", ad9361_id, wr_rdn, cmd_num);
		printf("error:This cmd is reserved for future use!\n");
		break;
	}
	*fsm = IDEL;
	AXI_REG_WRITE(axi_lite_addr, 58 * 4, (uint32_t )(cmd_inford & 0xFFFFFFFF));
	AXI_REG_WRITE(axi_lite_addr, 59 * 4,
			(uint32_t )(cmd_inford >> 32 & 0xFFFFFFFF));
	AXI_REG_WRITE(axi_lite_addr, 57 * 4, 1);
	AXI_REG_WRITE(axi_lite_addr, 57 * 4, 0);
	return 0;
}
