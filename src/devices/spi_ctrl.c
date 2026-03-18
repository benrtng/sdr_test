/******************************************************************************/
/***************************** Include Files **********************************/
/******************************************************************************/
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include "spi_ctrl.h"
#include "platform_drivers.h"
#include "parameters.h"
#include "io_control.h"
extern uint32_t axi_lite_addr;
uint32_t lmk04828_init_data_122p88[] = {//19.2MHz ref clock
		0x000090,
		0x000010,
		0x000200,
		0x000306,
		0x0004D0,
		0x00055B,
		0x000600,
		0x000C51,
		0x000D04,
		0x010019,
		0x010155,
		0x010255,
		0x010300,
		0x010420,
		0x010500,
		0x010670,
		0x010716,
		0x010819,
		0x010955,
		0x010A55,
		0x010B00,
		0x010C20,
		0x010D00,
		0x010E70,
		0x010F11,
		0x011019,
		0x011155,
		0x011255,
		0x011300,
		0x011400,
		0x011500,
		0x011670,
		0x011766,
		0x011819,
		0x011955,
		0x011A55,
		0x011B00,
		0x011C00,
		0x011D00,
		0x011E70,
		0x011F66,
		0x012019,
		0x012155,
		0x012255,
		0x012300,
		0x012400,
		0x012500,
		0x012670,
		0x012706,
		0x012800,//refout=96
		0x012955,
		0x012A55,
		0x012B00,
		0x012C00,
		0x012D00,
		0x012E70,
		0x012F61,//refout lvpecl20
		0x013000,
		0x013155,
		0x013255,
		0x013300,
		0x013400,
		0x013500,
		0x013670,
		0x013711,
		0x013820,
		0x013902,
		0x013A0C,//sysref 3072/1600=1.92
		0x013B80,
		0x013C00,
		0x013D08,
		0x013E03,
		0x013F03,//zero dalay
		0x014000,
		0x014100,
		0x014200,
		0x014391,
		0x014400,
		0x01457F,
		0x014638,
		0x01473A,
		0x014802,
		0x014901,
		0x014A02,
		0x014B1E,//1600mV
		0x014C00,
		0x014D00,
		0x014EC0,
		0x014F7F,
		0x015000,
		0x015102,
		0x015200,
		0x015300,//ja1 clkin 10MHz
		0x015428,//10/0.25=40
		0x015501,//sata clkin 96MHz
		0x015680,//96/0.25=384
		0x015700,//vctcxo clkin 10MHz
		0x015828,//10/0.25=40
		0x015901,//vcxo 96MHz
		0x015A80,//96/0.25=384
		0x015BD1,
		0x015C20,
		0x015D00,
		0x015E00,
		0x015F13,
		0x016000,
		0x016101,
		0x016204,//
		0x016300,
		0x016400,
		0x01650A,//zero dalay
		0x0171AA,
		0x017202,
		0x017C15,
		0x017D33,
		0x016600,
		0x016700,
		0x016804,//zero dalay
		0x016959,
		0x016A60,
		0x016B00,
		0x016C00,
		0x016D00,
		0x016E3B,
		0x017300,
		0x1FFD00,
		0x1FFE00,
		0x1FFF53,
		};
uint32_t lmk04828_init_data_200[] = {//19.2MHz ref clock
		0x000090,
		0x000010,
		0x000200,
		0x000306,
		0x0004D0,
		0x00055B,
		0x000600,
		0x000C51,
		0x000D04,
		0x01000C,
		0x010155,
		0x010255,
		0x010300,
		0x010420,
		0x010500,
		0x010670,
		0x010716,
		0x01080C,
		0x010955,
		0x010A55,
		0x010B00,
		0x010C20,
		0x010D00,
		0x010E70,
		0x010F11,
		0x01100C,
		0x011155,
		0x011255,
		0x011300,
		0x011400,
		0x011500,
		0x011670,
		0x011766,
		0x01180C,
		0x011955,
		0x011A55,
		0x011B00,
		0x011C00,
		0x011D00,
		0x011E70,
		0x011F66,
		0x01200C,
		0x012155,
		0x012255,
		0x012300,
		0x012400,
		0x012500,
		0x012670,
		0x012706,
		0x012819,//refout=96
		0x012955,
		0x012A55,
		0x012B00,
		0x012C00,
		0x012D00,
		0x012E70,
		0x012F61,//refout lvpecl20
		0x013019,
		0x013155,
		0x013255,
		0x013300,
		0x013400,
		0x013500,
		0x013670,
		0x013711,
		0x013800,
		0x013902,
		0x013A07,//sysref 2400/1920=1.25
		0x013B80,
		0x013C00,
		0x013D00,
		0x013E03,
		0x013F03,//zero dalay
		0x014000,
		0x014100,
		0x014200,
		0x014391,
		0x014400,
		0x01457F,
		0x014638,
		0x01473A,
		0x014802,
		0x014901,
		0x014A02,
		0x014B1E,//1600mV
		0x014C00,
		0x014D00,
		0x014EC0,
		0x014F7F,
		0x015000,
		0x015102,
		0x015200,
		0x015300,//ja1 clkin 10MHz
		0x015428,//10/0.25=40
		0x015501,//sata clkin 96MHz
		0x015680,//96/0.25=384
		0x015700,//vctcxo clkin 10MHz
		0x015828,//10/0.25=40
		0x015901,//vcxo 96MHz
		0x015A80,//96/0.25=384
		0x015BD1,
		0x015C20,
		0x015D00,
		0x015E00,
		0x015F13,
		0x016000,
		0x016101,
		0x0162A4,
		0x016300,
		0x016400,
		0x01650A,//zero dalay
		0x0171AA,
		0x017202,
		0x017C15,
		0x017D33,
		0x016600,
		0x016700,
		0x016805,//zero dalay
		0x016959,
		0x016A60,
		0x016B00,
		0x016C00,
		0x016D00,
		0x016E3B,
		0x017300,
		0x1FFD00,
		0x1FFE00,
		0x1FFF53,
		};
uint32_t lmk04828_init_data_240[] = {//19.2MHz ref clock
		0x000090,
		0x000010,
		0x000200,
		0x000306,
		0x0004D0,
		0x00055B,
		0x000600,
		0x000C51,
		0x000D04,
		0x01000A,
		0x010155,
		0x010255,
		0x010300,
		0x010420,
		0x010500,
		0x010670,
		0x010716,
		0x01080A,
		0x010955,
		0x010A55,
		0x010B00,
		0x010C20,
		0x010D00,
		0x010E70,
		0x010F11,
		0x01100A,
		0x011155,
		0x011255,
		0x011300,
		0x011400,
		0x011500,
		0x011670,
		0x011766,
		0x01180A,
		0x011955,
		0x011A55,
		0x011B00,
		0x011C00,
		0x011D00,
		0x011E70,
		0x011F66,
		0x01200A,
		0x012155,
		0x012255,
		0x012300,
		0x012400,
		0x012500,
		0x012670,
		0x012706,
		0x012819,//refout=96
		0x012955,
		0x012A55,
		0x012B00,
		0x012C00,
		0x012D00,
		0x012E70,
		0x012F61,//refout lvpecl20
		0x013019,
		0x013155,
		0x013255,
		0x013300,
		0x013400,
		0x013500,
		0x013670,
		0x013711,
		0x013800,
		0x013902,
		0x013A06,//sysref 2400/1600=1.5
		0x013B40,
		0x013C00,
		0x013D00,
		0x013E03,
		0x013F03,//zero dalay
		0x014000,
		0x014100,
		0x014200,
		0x014391,
		0x014400,
		0x01457F,
		0x014638,
		0x01473A,
		0x014802,
		0x014901,
		0x014A02,
		0x014B1E,//1600mV
		0x014C00,
		0x014D00,
		0x014EC0,
		0x014F7F,
		0x015000,
		0x015102,
		0x015200,
		0x015300,//ja1 clkin 10MHz
		0x015428,//10/0.25=40
		0x015501,//sata clkin 96MHz
		0x015680,//96/0.25=384
		0x015700,//vctcxo clkin 10MHz
		0x015828,//10/0.25=40
		0x015901,//vcxo 96MHz
		0x015A80,//96/0.25=384
		0x015BD1,
		0x015C20,
		0x015D00,
		0x015E00,
		0x015F13,
		0x016000,
		0x016101,
		0x0162A4,
		0x016300,
		0x016400,
		0x01650A,//zero dalay
		0x0171AA,
		0x017202,
		0x017C15,
		0x017D33,
		0x016600,
		0x016700,
		0x016805,//zero dalay
		0x016959,
		0x016A60,
		0x016B00,
		0x016C00,
		0x016D00,
		0x016E3B,
		0x017300,
		0x1FFD00,
		0x1FFE00,
		0x1FFF53,
		};
uint32_t lmk04828_init_data_204p8[] = {//19.2MHz ref clock
		0x000090,
		0x000010,
		0x000200,
		0x000306,
		0x0004D0,
		0x00055B,
		0x000600,
		0x000C51,
		0x000D04,
		0x010019,
		0x010155,
		0x010255,
		0x010300,
		0x010420,
		0x010500,
		0x010670,
		0x010716,
		0x01080F,
		0x010955,
		0x010A55,
		0x010B00,
		0x010C20,
		0x010D00,
		0x010E70,
		0x010F11,
		0x01100F,
		0x011155,
		0x011255,
		0x011300,
		0x011400,
		0x011500,
		0x011670,
		0x011766,
		0x01180F,
		0x011955,
		0x011A55,
		0x011B00,
		0x011C00,
		0x011D00,
		0x011E70,
		0x011F66,
		0x01200F,
		0x012155,
		0x012255,
		0x012300,
		0x012400,
		0x012500,
		0x012670,
		0x012706,
		0x012800,//refout=122.88
		0x012955,
		0x012A55,
		0x012B00,
		0x012C00,
		0x012D00,
		0x012E70,
		0x012F61,//refout lvpecl20
		0x013000,
		0x013155,
		0x013255,
		0x013300,
		0x013400,
		0x013500,
		0x013670,
		0x013711,
		0x013820,
		0x013902,
		0x013A0C,//sysref 3072/1600=1.92
		0x013B80,
		0x013C00,
		0x013D08,
		0x013E03,
		0x013F03,//zero dalay
		0x014000,
		0x014100,
		0x014200,
		0x014391,
		0x014400,
		0x01457F,
		0x014638,
		0x01473A,
		0x014802,
		0x014901,
		0x014A02,
		0x014B1E,//1600mV
		0x014C00,
		0x014D00,
		0x014EC0,
		0x014F7F,
		0x015000,
		0x015102,
		0x015200,
		0x015300,//ja1 clkin 10MHz
		0x015428,//10/0.25=40
		0x015501,//sata clkin 96MHz
		0x015680,//96/0.25=384
		0x015700,//vctcxo clkin 10MHz
		0x015828,//10/0.25=40
		0x015901,//vcxo 96MHz
		0x015A80,//96/0.25=384
		0x015BDF,
		0x015C20,
		0x015D00,
		0x015E00,
		0x015F13,
		0x016000,
		0x016101,
		0x016204,
		0x016300,
		0x016400,
		0x01650A,//zero dalay
		0x0171AA,
		0x017202,
		0x017C15,
		0x017D33,
		0x016600,
		0x016700,
		0x016804,//zero dalay
		0x016959,
		0x016A60,
		0x016B00,
		0x016C00,
		0x016D00,
		0x016E3B,
		0x017300,
		0x1FFD00,
		0x1FFE00,
		0x1FFF53,
		};
int32_t spi_write32(spi_device *spi, uint32_t val) {
	uint8_t buf[4];
	int32_t ret;
	uint32_t cmd = val;

	buf[0] = cmd >> 24;
	buf[1] = cmd >> 16;
	buf[2] = cmd >> 8;
	buf[3] = cmd & 0xFF;

	ret = spi_write_and_read(spi, buf, 4);
	return ret;
}
int32_t spi_write24(spi_device *spi, uint32_t val) {
	uint8_t buf[3];
	int32_t ret;
	uint32_t cmd = val;

	buf[0] = cmd >> 16;
	buf[1] = cmd >> 8;
	buf[2] = cmd & 0xFF;

	ret = spi_write_and_read(spi, buf, 3);
	return ret;
}
int32_t lmk04828_init(spi_device *spi, uint32_t freq) {
	int ret;
	int i;
	if (freq == 122.88e6)
		for (i = 0; i < ARRAY_SIZE(lmk04828_init_data_122p88); i++) {
			ret = spi_write24(spi, lmk04828_init_data_122p88[i]);
			mdelay(10);
		}
	else if (freq == 204.8e6)
		for (i = 0; i < ARRAY_SIZE(lmk04828_init_data_204p8); i++) {
			ret = spi_write24(spi, lmk04828_init_data_204p8[i]);
			mdelay(10);
		}
	else if (freq == 200e6)
		for (i = 0; i < ARRAY_SIZE(lmk04828_init_data_200); i++) {
			ret = spi_write24(spi, lmk04828_init_data_200[i]);
			mdelay(10);
		}
	else if (freq == 240e6)
		for (i = 0; i < ARRAY_SIZE(lmk04828_init_data_240); i++) {
			ret = spi_write24(spi, lmk04828_init_data_240[i]);
			mdelay(10);
		}
	printf("rf:%d,total register number=%d\n", spi->device_id+1, i);
	uint8_t val = lmk04828_spi_read(spi, 6);
	printf("rf:%d,lmk04828_reg[6]=%x\n", spi->device_id+1, val);
	return ret;
}
int32_t lmk04828_calc_gcd(uint32_t refclk_hz, uint16_t *div_vcxo,
		uint16_t *div_ref) {
	int gcd;
	gcd = Stein(refclk_hz, 96e6);
	printf("gcd=%d\n", gcd);
	while (gcd >= 300e3) {
		if (gcd % 2 == 0)
			gcd = gcd / 2;
		else if (gcd % 3 == 0)
			gcd = gcd / 3;
		else if (gcd % 5 == 0)
			gcd = gcd / 5;
		else
			break;
	}
	*div_vcxo = 96e6 / gcd;
	*div_ref = refclk_hz / gcd;
	printf("pfd=%d,div_vcxo=%d,div_ref=%d\n", gcd, *div_vcxo, *div_ref);
	return 0;
}
int32_t lmk04828_update_clkin0(spi_device *spi, uint16_t div_vcxo,
		uint16_t div_ref) {
	int ret;
	ret = spi_write24(spi, 0x015300 | (div_ref >> 8));
	ret = spi_write24(spi, 0x015400 | (div_ref & 0xff));
	ret = spi_write24(spi, 0x015900 | (div_vcxo >> 8));
	ret = spi_write24(spi, 0x015A00 | (div_vcxo & 0xff));
	spi_write24(spi, 0x015BDF);	//1550uA
	return ret;
}
int32_t lmk04828_update_sysref_pulse(spi_device *spi) {
	int ret;
	ret = spi_write24(spi, 0x0144FF);
	ret = spi_write24(spi, 0x014352);
	ret = spi_write24(spi, 0x013902);
	return ret;
}
uint32_t lmk04828_update_man_dac(spi_device *spi, uint16_t man_dac) {
	int ret;
	uint16_t value;
	if (man_dac < 500)
		value = 0;
	else if (man_dac > 2700)
		value = 1023;
	else
		value = round((((float) man_dac - 500) * 1023) / 2200);
	printf("man_dac=%d,dac_value=%d\n", man_dac, value);
	ret = spi_write24(spi, 0x014B1C | ((value >> 8) & 0x3));
	ret = spi_write24(spi, 0x014C00 | (value & 0xff));
	return man_dac;
}
int32_t lmk04828_get_dac_value(spi_device *spi, uint16_t *man_dac) {
	uint16_t value;
	value = lmk04828_spi_read(spi, 0x184);
	value = ((value & 0xc0) << 2) | (lmk04828_spi_read(spi, 0x185) & 0xff);
	printf("dac_value=%d\n", value);
	*man_dac = (uint16_t) (round((float) value * 2200 / 1024 + 500));
	return 0;
}
int32_t lmk04828_holdover_en(spi_device *spi, uint16_t enable) {
	int ret;
	ret = spi_write24(spi, 0x014B16 | ((enable & 0x1) << 3));
	ret = spi_write24(spi, 0x014C00);
	return ret;
}
int32_t lmk04828_set_sysref_sync_shots(spi_device *spi) {
	int ret;
	ret = spi_write24(spi, 0x016A20);
	return ret;
}
int32_t lmk04828_set_sysref_sync_cont(spi_device *spi) {
	int ret;
	ret = spi_write24(spi, 0x016A60);
	return ret;
}
int32_t lmk04828_set_sysref_shots(spi_device *spi, uint32_t mode) {
	int ret;
	ret = spi_write24(spi, 0x013E00 | (mode & 0x3));
	return ret;
}
int32_t lmk04828_send_sync_pol(spi_device *spi) {
	int ret;
	ret = spi_write24(spi, 0x0143B1);
	ret = spi_write24(spi, 0x014391);
	return ret;
}
int32_t lmk04828_spi_readm(spi_device *spi, uint32_t reg,
		uint8_t *rbuf)
{
	uint8_t buf[3];
	int32_t ret;
	uint16_t cmd;

	cmd = 0x8000 | (reg & 0x1FFF);
	buf[0] = cmd >> 8;
	buf[1] = cmd & 0xFF;
	buf[2] = 0;
	ret = spi_write_and_read(spi, buf, 3);
	*rbuf=buf[2];
	return ret;
}
int32_t lmk04828_spi_read(spi_device *spi, uint32_t reg)
{
	uint8_t buf;
	int32_t ret;

	ret = lmk04828_spi_readm(spi, reg, &buf);
	if (ret < 0)
		return ret;
	return buf;
}
uint32_t auxdac_update_register(spi_device *spi, uint32_t config_value_mv) {
	int ret;
	uint32_t config_update = 0;
	if (config_value_mv >= 3300)
		config_value_mv = 3300;
	uint32_t config_value = config_value_mv * 65536 / 3300;
	uint32_t value_register = (config_value << 4) & 0xffff0;
	config_update = 0x300000 | value_register;
	printf("auxdac %dmV\n", config_value_mv);
	printf("auxdac %d\n", config_value);
	ret = spi_write24(spi, config_update);
	return config_value_mv;
}

int32_t Stein(int32_t x, int32_t y) {
	if (x < y) {
		int32_t tmp = x;
		x = y;
		y = tmp;
	}
	if (x % y == 0) {
		return y;
	}
	if (x % 2 == 0 && y % 2 == 0) {
		return 2 * Stein(x >> 1, y >> 1);
	} else if (x % 2 == 0 && y % 2 != 0) {
		return Stein(x >> 1, y);
	} else if (x % 2 != 0 && y % 2 == 0) {
		return Stein(x, y >> 1);
	} else if (x % 2 != 0 && y % 2 != 0) {
		return Stein(x, (x - y) >> 1);
	}
}
int32_t set_spi_txatt(uint32_t mask, uint32_t att) {
	att = att / 500;
	//[5:0] 0=0dB,63=31.5dB, [9:6] rx ch4-1, [13:10] tx ch4-1
	AXI_REG_WRITE(axi_lite_addr, 12 * 4, att | ((mask & 0x0f) << 10));
	AXI_REG_WRITE(axi_lite_addr, 13 * 4, 1);	//att_en
	mdelay(1);
	AXI_REG_WRITE(axi_lite_addr, 13 * 4, 0);	//att_en
}
int32_t set_spi_rxatt(uint32_t mask, uint32_t att) {
	att = att / 500;
	//[5:0] 0=0dB,63=31.5dB, [9:6] rx ch4-1, [13:10] tx ch4-1
	AXI_REG_WRITE(axi_lite_addr, 12 * 4, att | ((mask & 0x0f) << 6));
	AXI_REG_WRITE(axi_lite_addr, 13 * 4, 1);	//att_en
	mdelay(1);
	AXI_REG_WRITE(axi_lite_addr, 13 * 4, 0);	//att_en
}
int32_t set_scale_txatt(uint32_t ch, uint32_t att) {
	float att_f;
	att_f = att / 2e4;
	printf("ch=%d,datt=%dmdB,", ch, att);
	att = round(1 / pow(10, att_f) * 1023);
	printf("scale=%d\n", att);
	AXI_REG_WRITE(axi_lite_addr, (22 + ch) * 4, att); //scale
}
