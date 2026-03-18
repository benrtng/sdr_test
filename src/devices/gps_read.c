#include "gps_read.h"
#include "platform_drivers.h"
#include <stdio.h>
#include <math.h>
extern uint32_t axi_lite_addr;

double ntohlf(uint64_t p) {
	DOUBLEType tmpf;
	tmpf.b.llo1 = p >> 56 & 0xff;
	tmpf.b.lo1 = p >> 48 & 0xff;
	tmpf.b.hi1 = p >> 40 & 0xff;
	tmpf.b.hhi1 = p >> 32 & 0xff;
	tmpf.b.llo2 = p >> 24 & 0xff;
	tmpf.b.lo2 = p >> 16 & 0xff;
	tmpf.b.hi2 = p >> 8 & 0xff;
	tmpf.b.hhi2 = p & 0xff;

	return tmpf.f;
}
uint32_t gps_read_info_tri(gps_info *info) {

	uint64_t time = AXI_REG_READ(axi_lite_addr, 101 * 4)
			| ((uint64_t) AXI_REG_READ(axi_lite_addr, 102 * 4)) << 32;
	uint64_t latitude = AXI_REG_READ(axi_lite_addr, 103 * 4)
			| ((uint64_t) AXI_REG_READ(axi_lite_addr, 104 * 4)) << 32;
	uint64_t longitude = AXI_REG_READ(axi_lite_addr, 105 * 4)
			| ((uint64_t) AXI_REG_READ(axi_lite_addr, 106 * 4)) << 32;
	uint64_t altitude = AXI_REG_READ(axi_lite_addr, 107 * 4)
			| ((uint64_t) AXI_REG_READ(axi_lite_addr, 108 * 4)) << 32;

	info->g_location.time = time;
	info->g_location.latitude= latitude;
	info->g_location.longitude= longitude;
	info->g_location.altitude=altitude;

	info->g_location.time_24h.second = time & 0xff;
	info->g_location.time_24h.minute = (time >> 8) & 0xff;
	info->g_location.time_24h.hour = ((time >> 16) & 0xff) + 8;
	info->g_location.time_24h.day = (time >> 24) & 0xff;
	info->g_location.time_24h.month = (time >> 32) & 0xff;
	uint32_t year1 = (((uint32_t) PP_HTONL_v3(time >> 40) >> 16) & 0xffff);
	info->g_location.time_24h.year = year1;

	info->g_location.longitude_f = ntohlf(longitude) * 180 / M_PI;
	info->g_location.latitude_f = ntohlf(latitude) * 180 / M_PI;
	info->g_location.altitude_f = ntohlf(altitude);

	uint64_t status = AXI_REG_READ(axi_lite_addr, 109 * 4)
			| ((uint64_t) AXI_REG_READ(axi_lite_addr, 110 * 4)) << 32;
	info->g_status.receiver_mode = status & 0xff;
	info->g_status.disciplining_mode = (status >> 8) & 0xff;
	info->g_status.minor_alarms = (status >> 16) & 0xff;
	info->g_status.gnss_decoding_status = (status >> 32) & 0xff;
	info->g_status.disciplining_activity = (status >> 40) & 0xff;
	info->g_status.pps_indication = (status >> 48) & 0xff;
	info->g_status.pps_reference = (status >> 56) & 0xff;

	return info->g_status.gnss_decoding_status;
}

uint32_t gps_read_info_ubl(gps_info *info) {
	uint8_t gps_locked_flag = 0;
	uint64_t time = AXI_REG_READ(axi_lite_addr, 101 * 4)
			| ((uint64_t) AXI_REG_READ(axi_lite_addr, 102 * 4)) << 32;

	int32_t latitude = AXI_REG_READ(axi_lite_addr, 103 * 4);

	int32_t longitude = AXI_REG_READ(axi_lite_addr, 105 * 4);

	int32_t height_sealevel = AXI_REG_READ(axi_lite_addr, 107 * 4);

	info->g_location.time = time;
	info->g_location.latitude_ubl= latitude/10000000;
	info->g_location.longitude_ubl= longitude/10000000;
	info->g_location.height_sealevel=height_sealevel;//unit:mm


	info->g_location.time_24h.second = (time >> 48) & 0xff;
	info->g_location.time_24h.minute = (time >> 40) & 0xff;
	info->g_location.time_24h.hour = ((time >> 32) & 0xff) + 8;
	info->g_location.time_24h.day = (time >> 24) & 0xff;
	info->g_location.time_24h.month = (time >> 16) & 0xff;
	uint32_t year1 = (uint32_t)(time & 0xffff);
	info->g_location.time_24h.year = year1;

	info->g_location.longitude_f_ubl = ((float)longitude)/10000000;
	info->g_location.latitude_f_ubl = ((float)latitude)/10000000;
	info->g_location.height_sealevel_f = ((float)height_sealevel)/1000;//unit:m

	uint32_t status = AXI_REG_READ(axi_lite_addr, 109 * 4);
	info->g_status.gnss_fix_type = status & 0xff;
	info->g_status.gnss_fix_status_flag = (status >> 8) & 0xff;
	info->g_status.gnss_additional_flag = (status >> 16) & 0xff;
	info->g_status.num_satellite = (status >> 24) & 0xff;


	if(info->g_status.gnss_fix_type == 2 || info->g_status.gnss_fix_type == 3){
		gps_locked_flag = 1;//GPS locked!
	}else{
		gps_locked_flag = 0;//GPS unlocked!
	}

	return gps_locked_flag;
}

/*
 * Read NAV-PVT directly from PS UART, bypassing FPGA parser.
 * Scans UART RX buffer for UBX header B5 62 01 07, then reads
 * the 92-byte payload. Returns 1 if fix (2D/3D), 0 otherwise.
 */
/*
 * Call this frequently (e.g. every iteration of main loop) to drain
 * the PS UART FIFO before it overflows. NAV-PVT is 100 bytes but
 * the FIFO is only 64 bytes, so we must drain faster than 1Hz.
 */
uint8_t gps_uart_buf[2048];
int gps_uart_len = 0;

void gps_uart_drain(XUartPs *uart) {
	if (gps_uart_len >= (int)sizeof(gps_uart_buf) - 128)
		gps_uart_len = 0; /* reset if buffer full */
	int n = XUartPs_Recv(uart, &gps_uart_buf[gps_uart_len],
			sizeof(gps_uart_buf) - gps_uart_len);
	gps_uart_len += n;
}

uint32_t gps_read_uart_pvt(XUartPs *uart, gps_info *info) {
	/* Drain any pending bytes first */
	gps_uart_drain(uart);

	if (gps_uart_len < 100)
		return 2; /* not enough data for a NAV-PVT frame */

	/* Find the last complete NAV-PVT frame in the buffer */
	int last = -1;
	for (int i = 0; i <= gps_uart_len - 100; i++) {
		if (gps_uart_buf[i] == 0xB5 && gps_uart_buf[i+1] == 0x62 &&
			gps_uart_buf[i+2] == 0x01 && gps_uart_buf[i+3] == 0x07 &&
			gps_uart_buf[i+4] == 0x5C && gps_uart_buf[i+5] == 0x00) {
			last = i;
		}
	}

	/* NOTE: caller must reset gps_uart_len = 0 after parsing all message types */

	if (last < 0)
		return 2; /* no valid NAV-PVT found */

	uint8_t *p = &gps_uart_buf[last + 6]; /* payload after 6-byte header */

	/* NAV-PVT payload offsets (UBX protocol spec) */
	uint16_t year   = p[4] | (p[5] << 8);
	uint8_t  month  = p[6];
	uint8_t  day    = p[7];
	uint8_t  hour   = p[8];
	uint8_t  minute = p[9];
	uint8_t  second = p[10];
	uint8_t  fixType = p[20];
	uint8_t  flags   = p[21];
	uint8_t  flags2  = p[22];
	uint8_t  numSV   = p[23];

	int32_t lon = p[24] | (p[25] << 8) | (p[26] << 16) | (p[27] << 24);
	int32_t lat = p[28] | (p[29] << 8) | (p[30] << 16) | (p[31] << 24);
	int32_t hMSL = p[36] | (p[37] << 8) | (p[38] << 16) | (p[39] << 24);

	info->g_location.time_24h.year   = year;
	info->g_location.time_24h.month  = month;
	info->g_location.time_24h.day    = day;
	info->g_location.time_24h.hour   = hour;
	info->g_location.time_24h.minute = minute;
	info->g_location.time_24h.second = second;

	info->g_location.latitude_f_ubl  = ((float)lat) / 10000000;
	info->g_location.longitude_f_ubl = ((float)lon) / 10000000;
	info->g_location.height_sealevel_f = ((float)hMSL) / 1000;

	info->g_status.gnss_fix_type = fixType;
	info->g_status.gnss_fix_status_flag = flags;
	info->g_status.gnss_additional_flag = flags2;
	info->g_status.num_satellite = numSV;

	return (fixType == 2 || fixType == 3) ? 1 : 0;
}

/*
 * Parse MON-HW from the drain buffer. Returns 1 if found, 0 if not.
 * MON-HW: class=0A id=09, payload=60 bytes, total frame=68 bytes.
 */
int gps_parse_mon_hw(uint8_t *aStatus, uint8_t *aPower, uint8_t *jamInd,
		uint16_t *noiseLevel, uint16_t *agcCnt) {
	int last = -1;
	for (int i = 0; i <= gps_uart_len - 68; i++) {
		if (gps_uart_buf[i] == 0xB5 && gps_uart_buf[i+1] == 0x62 &&
			gps_uart_buf[i+2] == 0x0A && gps_uart_buf[i+3] == 0x09 &&
			gps_uart_buf[i+4] == 0x3C && gps_uart_buf[i+5] == 0x00) {
			last = i;
		}
	}
	if (last < 0)
		return 0;

	uint8_t *p = &gps_uart_buf[last + 6];
	*noiseLevel = p[16] | (p[17] << 8);
	*agcCnt     = p[18] | (p[19] << 8);
	*aStatus    = p[20];
	*aPower     = p[21];
	*jamInd     = p[45];
	return 1;
}

/*
 * Parse NAV-SAT response from drain buffer. Prints satellite summary.
 * NAV-SAT: class=01 id=35, variable length. Header 8 bytes + 12 bytes per SV.
 * Returns numSvs, or -1 if not found.
 */
int gps_parse_nav_sat(void) {
	/* Find NAV-SAT header: B5 62 01 35 */
	int last = -1;
	for (int i = 0; i <= gps_uart_len - 14; i++) {
		if (gps_uart_buf[i] == 0xB5 && gps_uart_buf[i+1] == 0x62 &&
			gps_uart_buf[i+2] == 0x01 && gps_uart_buf[i+3] == 0x35) {
			uint16_t plen = gps_uart_buf[i+4] | (gps_uart_buf[i+5] << 8);
			/* Verify we have the full frame */
			if (i + 6 + plen + 2 <= gps_uart_len)
				last = i;
		}
	}
	if (last < 0)
		return -1;

	uint16_t plen = gps_uart_buf[last+4] | (gps_uart_buf[last+5] << 8);
	uint8_t *p = &gps_uart_buf[last + 6]; /* payload */
	uint8_t numSvs = p[5];

	if (plen < 8 + (uint16_t)numSvs * 12)
		return -1;

	static const char *gnss_names[] = {"GPS", "SBAS", "GAL", "BDS", "IMES", "QZSS", "GLO"};

	/* Count strong (>20dB) and used satellites */
	int strong = 0, used_count = 0;
	for (int s = 0; s < numSvs && s < 32; s++) {
		uint8_t *sv = &p[8 + s * 12];
		uint8_t cno = sv[2];
		uint32_t flags = sv[8] | (sv[9] << 8) | (sv[10] << 16) | (sv[11] << 24);
		if (cno > 20) strong++;
		if ((flags >> 3) & 1) used_count++;
	}

	printf("SAT: seen=%d strong=%d used=%d [", numSvs, strong, used_count);

	/* Print per-satellite: gnssId, svId, cno */
	int printed = 0;
	for (int s = 0; s < numSvs && s < 32; s++) {
		uint8_t *sv = &p[8 + s * 12];
		uint8_t gnssId = sv[0];
		uint8_t svId   = sv[1];
		uint8_t cno    = sv[2];
		int8_t  elev   = (int8_t)sv[3];
		uint32_t flags = sv[8] | (sv[9] << 8) | (sv[10] << 16) | (sv[11] << 24);
		int used = (flags >> 3) & 1;

		if (cno > 0) { /* only print satellites with signal */
			const char *name = (gnssId < 7) ? gnss_names[gnssId] : "?";
			printf("%s%s%02d=%ddB", printed ? "," : "",
					name, svId, cno);
			if (used) printf("*");
			printed++;
		}
	}
	if (!printed) printf("none");
	printf("] need 3+ strong(>20dB) for fix\n");

	return numSvs;
}

/*
 * Parse MON-VER response. Returns 1 if found.
 * MON-VER: class=0A id=04, payload >= 40 bytes.
 * First 30 bytes = swVersion (ASCII), next 10 = hwVersion (ASCII).
 */
int gps_parse_mon_ver(char *swVer, char *hwVer) {
	int last = -1;
	for (int i = 0; i <= gps_uart_len - 48; i++) {
		if (gps_uart_buf[i] == 0xB5 && gps_uart_buf[i+1] == 0x62 &&
			gps_uart_buf[i+2] == 0x0A && gps_uart_buf[i+3] == 0x04) {
			uint16_t plen = gps_uart_buf[i+4] | (gps_uart_buf[i+5] << 8);
			if (plen >= 40 && i + 6 + plen + 2 <= gps_uart_len)
				last = i;
		}
	}
	if (last < 0)
		return 0;

	uint8_t *p = &gps_uart_buf[last + 6];
	for (int j = 0; j < 30; j++) swVer[j] = p[j];
	swVer[30] = '\0';
	for (int j = 0; j < 10; j++) hwVer[j] = p[30 + j];
	hwVer[10] = '\0';
	return 1;
}

void gps_send_nav_sat_poll(XUartPs *uart) {
	uint8_t nav_sat_poll[] = {
		0xB5, 0x62, 0x01, 0x35, 0x00, 0x00,
		0x36, 0xA3
	};
	u32 base = uart->Config.BaseAddress;
	for (int i = 0; i < (int)sizeof(nav_sat_poll); i++)
		XUartPs_SendByte(base, nav_sat_poll[i]);
}

void gps_send_mon_ver_poll(XUartPs *uart) {
	uint8_t mon_ver_poll[] = {
		0xB5, 0x62, 0x0A, 0x04, 0x00, 0x00,
		0x0E, 0x34
	};
	u32 base = uart->Config.BaseAddress;
	for (int i = 0; i < (int)sizeof(mon_ver_poll); i++)
		XUartPs_SendByte(base, mon_ver_poll[i]);
}

void gps_send_upd_sos_save(XUartPs *uart) {
	uint8_t upd_sos_save[] = {
		0xB5, 0x62, 0x09, 0x14, 0x04, 0x00,
		0x00, 0x00, 0x00, 0x00,
		0x21, 0xEC
	};
	u32 base = uart->Config.BaseAddress;
	for (int i = 0; i < (int)sizeof(upd_sos_save); i++)
		XUartPs_SendByte(base, upd_sos_save[i]);
	printf("GPS: UPD-SOS saved (nav backup to flash)\n");
}

/*
 * Re-send baud switch + NAV-PVT enable to GPS after it internally reset
 * and reverted to factory 9600. No flash save — RAM only.
 */
void gps_reconfig_from_9600(XUartPs *uart) {
	u32 base = uart->Config.BaseAddress;
	int i;

	/* CFG-PRT: 115200 baud, UBX+NMEA output */
	uint8_t cfg_prt_115200[] = {
		0xB5, 0x62, 0x06, 0x00, 0x14, 0x00,
		0x01, 0x00, 0x00, 0x00, 0xD0, 0x08, 0x00, 0x00,
		0x00, 0xC2, 0x01, 0x00,
		0x07, 0x00,
		0x03, 0x00,
		0x00, 0x00, 0x00, 0x00,
		0xC0, 0x7E
	};
	/* CFG-MSG: enable NAV-PVT at 1Hz on UART1 */
	uint8_t cfg_msg_pvt[] = {
		0xB5, 0x62, 0x06, 0x01, 0x08, 0x00,
		0x01, 0x07, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00,
		0x18, 0xE1
	};
	/* CFG-MSG: enable MON-HW at 1Hz on UART1 (class=0A, id=09) */
	uint8_t cfg_msg_monhw[] = {
		0xB5, 0x62, 0x06, 0x01, 0x08, 0x00,
		0x0A, 0x09, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00,
		0x23, 0x37
	};

	printf("GPS: reconfiguring from 9600...\n");

	/* Send CFG-PRT at 9600 */
	XUartPs_SetBaudRate(uart, 9600);
	{ uint8_t _fb[256]; while (XUartPs_Recv(uart, _fb, sizeof(_fb)) > 0); }
	for (i = 0; i < (int)sizeof(cfg_prt_115200); i++)
		XUartPs_SendByte(base, cfg_prt_115200[i]);
	mdelay(100);

	/* Switch PS UART back to 115200 */
	XUartPs_SetBaudRate(uart, 115200);
	mdelay(100);
	{ uint8_t _fb[256]; while (XUartPs_Recv(uart, _fb, sizeof(_fb)) > 0); }

	/* Enable NAV-PVT at 1Hz */
	for (i = 0; i < (int)sizeof(cfg_msg_pvt); i++)
		XUartPs_SendByte(base, cfg_msg_pvt[i]);
	mdelay(100);

	/* Enable MON-HW at 1Hz */
	for (i = 0; i < (int)sizeof(cfg_msg_monhw); i++)
		XUartPs_SendByte(base, cfg_msg_monhw[i]);
	mdelay(200);
	{ uint8_t _fb[256]; while (XUartPs_Recv(uart, _fb, sizeof(_fb)) > 0); }

	/* Reset the drain buffer */
	gps_uart_len = 0;

	printf("GPS: reconfig done\n");
}
