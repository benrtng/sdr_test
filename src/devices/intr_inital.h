/*
 * intr_inital.h
 *
 *  Created on: 2018Äê3ÔÂ25ÈÕ
 *      Author: liche
 */

#ifndef SRC_INTR_INITAL_H_
#define SRC_INTR_INITAL_H_
int32_t intr_inital() {
	int32_t Status;
	Status = ScuGicInterruptSetup(&InterruptController,
			XPAR_SCUGIC_SINGLE_DEVICE_ID);
	Status = XScuGic_Connect(&InterruptController, CONFIG_IRQ,
			(Xil_ExceptionHandler) INTR_IRQHandler, 0);
	XScuGic_SetPriorityTriggerType(&InterruptController, CONFIG_IRQ, 8, 3);
	XScuGic_Enable(&InterruptController, CONFIG_IRQ);
return Status;
}
#endif /* SRC_INTR_INITAL_H_ */
