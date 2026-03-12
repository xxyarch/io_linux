#include"XIIC.h"


bool XIIC::Transmit(unsigned char count) {
	unsigned short index = 0;
	unsigned int status;

	IisrEnable(XIIC_INTR_TX_ERROR_MASK | XIIC_INTR_ARB_LOST_MASK);
	WriteReg(XIIC_IISR_OFFSET, XIIC_INTR_TX_ERROR_MASK | XIIC_INTR_ARB_LOST_MASK);

	while (true) {
		status = ReadReg(XIIC_IISR_OFFSET);
		if (status &(XIIC_INTR_TX_ERROR_MASK | XIIC_INTR_ARB_LOST_MASK)) {
			WriteReg(XIIC_CR_REG_OFFSET, 0x03);
			WriteReg(XIIC_CR_REG_OFFSET, 0x01);
			return false;
		}

		if (!IsTxFifoEmpty()) {
			MicroTimer::MicroDelay(1000);
			continue;
		}

		if (count == index)
			break;

		WriteReg(XIIC_DTR_REG_OFFSET, sendbuf[index]);
		index++;
	}
	return true;
};