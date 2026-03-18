/*
 * intr_define.h
 *
 *  Created on: 2018Äê3ÔÂ25ÈÕ
 *      Author: liche
 */

#ifndef SRC_INTR_DEFINE_H_
#define SRC_INTR_DEFINE_H_
#include "xscugic.h"
#define CONFIG_IRQ 121   //Group0 128:121, linux IRQ 96:89
#define	XSCUGIC_PCELL_ID	0xB105F00DU
s32  XScuGic_SelfTest(XScuGic *InstancePtr)
{
	u32 RegValue1 = 0U;
	u32 Index;
	s32 Status;

	/*
	 * Assert the arguments
	 */
	Xil_AssertNonvoid(InstancePtr != NULL);
	Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

	/*
	 * Read the ID registers.
	 */
	for (Index = 0U; Index <= 3U; Index++) {
		RegValue1 |= XScuGic_DistReadReg(InstancePtr,
				((u32)XSCUGIC_PCELLID_OFFSET + (Index * 4U))) <<
						(Index * 8U);
	}

	if (XSCUGIC_PCELL_ID != RegValue1) {
		Status = XST_FAILURE;
	} else {
		Status = XST_SUCCESS;
	}
	return Status;
}
/************************interrupt****************************************/
XScuGic InterruptController;
int ScuGicInterruptSetup(XScuGic *IntcInstancePtr, u16 DeviceId) {

	int Status;
	static XScuGic_Config *GicConfig;

	GicConfig = XScuGic_LookupConfig(DeviceId);
	if (NULL == GicConfig) {
		return XST_FAILURE;
	}

	Status = XScuGic_CfgInitialize(IntcInstancePtr, GicConfig,
			GicConfig->CpuBaseAddress);
	if (Status != XST_SUCCESS) {
		return XST_FAILURE;
	}
	Status = XScuGic_SelfTest(&InterruptController);
	if (Status != XST_SUCCESS) {
		return XST_FAILURE;
	}
	Xil_ExceptionInit();
	Xil_ExceptionRegisterHandler(XIL_EXCEPTION_ID_IRQ_INT,
			(Xil_ExceptionHandler) XScuGic_InterruptHandler, IntcInstancePtr);
	Xil_ExceptionEnable();
	return XST_SUCCESS;
}

#endif /* SRC_INTR_DEFINE_H_ */
