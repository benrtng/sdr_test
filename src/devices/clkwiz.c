#include "io_control.h"
#include "clkwiz.h"
#include <stdio.h>
extern uint64_t FS_ADC;
void clkwiz(uint32_t clkwiz_addr, uint32_t refclk, uint32_t samplerate_hz) {
	uint32_t vco_max = 1600e6;
	uint32_t vco_min = 800e6;
	uint32_t mult_min, mult_max;
	uint32_t vco;
	uint32_t clkfb_mult, clkfb_frac, divde;
	mult_max = vco_max / samplerate_hz;
	mult_min = vco_min / samplerate_hz;
	for (int i = mult_min; i <= mult_max; i++) {
		vco = i * samplerate_hz;
		if (vco >= vco_min && vco <= vco_max) {
			clkfb_mult = vco / refclk;
			clkfb_frac = (vco - refclk * clkfb_mult) / (refclk / 1000);
			if (clkfb_frac % 125 == 0 && clkfb_frac < 1000) {
				divde = vco / samplerate_hz;
				break;
			}
		}
	}
	printf("refclk=%d,clkout=%d\n", refclk, samplerate_hz);
	printf("vco=%d,clkfb_mult=%d,clkfb_frac=%d,divde=%d\n", vco, clkfb_mult,
			clkfb_frac, divde);
	uint32_t val_out;
	/*check if clock initial locked*/
	val_out = AXI_REG_READ(clkwiz_addr, 0x4);	//read status register
	while (val_out == 0) {
		val_out = AXI_REG_READ(clkwiz_addr, 0x4);	//read status register
		printf("clock lock=%d\n", val_out);
	}
	//Bit[25:16] CLKFBOUT_FRAC Multiply;Bit[15:8] CLKFBOUT_MULT;Bit[7:0] DIVCLK_DIVIDE
	AXI_REG_WRITE(clkwiz_addr, 0x200, clkfb_frac << 16 | clkfb_mult << 8 | 1);
	//Bit[17:8] CLKOUT0_FRAC Divide;Bit[7:0] CLKOUT0_DIVIDE
	AXI_REG_WRITE(clkwiz_addr, 0x208, divde);//CLKOUT0_DIVIDE
	printf("CLKOUT0_DIVIDE=%d\n", AXI_REG_READ(clkwiz_addr, 0x208) & 0Xff);
	AXI_REG_WRITE(clkwiz_addr, 0x214, divde);//CLKOUT1_DIVIDE
	printf("CLKOUT1_DIVIDE=%d\n", AXI_REG_READ(clkwiz_addr, 0x214) & 0Xff);
	val_out = AXI_REG_READ(clkwiz_addr, 0x4);	//read status register
	while (val_out == 0) {
		val_out = AXI_REG_READ(clkwiz_addr, 0x4);	//read status register
		printf("clock lock=%d \n", val_out);
	}
	/*Loads Clock Configuration Register values to the internal register*/
	AXI_REG_WRITE(clkwiz_addr, 0x25C, 0x3);
	/*check if configure done*/
	val_out = AXI_REG_READ(clkwiz_addr, 0x4);
	while (val_out == 0) {
		val_out = AXI_REG_READ(clkwiz_addr, 0x4);	//read status register
		printf("clock lock=%d \n", val_out);
	}
	printf("mmcm clock rate is %dHz\n", samplerate_hz);
}
