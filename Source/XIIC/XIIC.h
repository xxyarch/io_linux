#pragma once
#include"../MicroDelay/MicroTimer.h"

/** @name Register Map
 *
 * Register offsets for the XIic device.
 * @{
 */
#define XIIC_DGIER_OFFSET	0x1C  /**< Global Interrupt Enable Register */
#define XIIC_IISR_OFFSET	0x20  /**< Interrupt Status Register */
#define XIIC_IIER_OFFSET	0x28  /**< Interrupt Enable Register */
#define XIIC_RESETR_OFFSET	0x40  /**< Reset Register */
#define XIIC_CR_REG_OFFSET	0x100 /**< Control Register */
#define XIIC_SR_REG_OFFSET	0x104 /**< Status Register */
#define XIIC_DTR_REG_OFFSET	0x108 /**< Data Tx Register */
#define XIIC_DRR_REG_OFFSET	0x10C /**< Data Rx Register */
#define XIIC_ADR_REG_OFFSET	0x110 /**< Address Register */
#define XIIC_TFO_REG_OFFSET	0x114 /**< Tx FIFO Occupancy */
#define XIIC_RFO_REG_OFFSET	0x118 /**< Rx FIFO Occupancy */
#define XIIC_TBA_REG_OFFSET	0x11C /**< 10 Bit Address reg */
#define XIIC_RFD_REG_OFFSET	0x120 /**< Rx FIFO Depth reg */
#define XIIC_GPO_REG_OFFSET	0x124 /**< Output Register */
/* @} */

/**
 * @name Control Register masks (CR) mask(s)
 * @{
 */
#define XIIC_CR_ENABLE_DEVICE_MASK	0x00000001 /**< Device enable = 1 */
#define XIIC_CR_TX_FIFO_RESET_MASK	0x00000002 /**< Transmit FIFO reset=1 */
#define XIIC_CR_MSMS_MASK		0x00000004 /**< Master starts Txing=1 */
#define XIIC_CR_DIR_IS_TX_MASK		0x00000008 /**< Dir of Tx. Txing=1 */
#define XIIC_CR_NO_ACK_MASK		0x00000010 /**< Tx Ack. NO ack = 1 */
#define XIIC_CR_REPEATED_START_MASK	0x00000020 /**< Repeated start = 1 */
#define XIIC_CR_GENERAL_CALL_MASK	0x00000040 /**< Gen Call enabled = 1 */
/* @} */

/**
 * @name Status Register masks (SR) mask(s)
 * @{
 */
#define XIIC_SR_GEN_CALL_MASK		  0x00000001 /**< 1 = A Master issued a GC */
#define XIIC_SR_ADDR_AS_SLAVE_MASK	  0x00000002 /**< 1 = When addressed as slave */
#define XIIC_SR_BUS_BUSY_MASK		  0x00000004 /**< 1 = Bus is busy */
#define XIIC_SR_MSTR_RDING_SLAVE_MASK 0x00000008 /**< 1 = Dir: Master <-- slave */
#define XIIC_SR_TX_FIFO_FULL_MASK	  0x00000010 /**< 1 = Tx FIFO full */
#define XIIC_SR_RX_FIFO_FULL_MASK	  0x00000020 /**< 1 = Rx FIFO full */
#define XIIC_SR_RX_FIFO_EMPTY_MASK	  0x00000040 /**< 1 = Rx FIFO empty */
#define XIIC_SR_TX_FIFO_EMPTY_MASK	  0x00000080 /**< 1 = Tx FIFO empty */
/* @} */


/** @name IIC Device Interrupt Status/Enable (INTR) Register Masks
 *
 * <b> Interrupt Status Register (IISR) </b>
 *
 * This register holds the interrupt status flags for the Spi device.
 *
 * <b> Interrupt Enable Register (IIER) </b>
 *
 * This register is used to enable interrupt sources for the IIC device.
 * Writing a '1' to a bit in this register enables the corresponding Interrupt.
 * Writing a '0' to a bit in this register disables the corresponding Interrupt.
 *
 * IISR/IIER registers have the same bit definitions and are only defined once.
 * @{
 */
#define XIIC_INTR_ARB_LOST_MASK	0x00000001 /**< 1 = Arbitration lost */
#define XIIC_INTR_TX_ERROR_MASK	0x00000002 /**< 1 = Tx error/msg complete */
#define XIIC_INTR_TX_EMPTY_MASK	0x00000004 /**< 1 = Tx FIFO/reg empty */
#define XIIC_INTR_RX_FULL_MASK	0x00000008 /**< 1 = Rx FIFO/reg=OCY level */
#define XIIC_INTR_BNB_MASK	    0x00000010 /**< 1 = Bus not busy */
#define XIIC_INTR_AAS_MASK	    0x00000020 /**< 1 = When addr as slave */
#define XIIC_INTR_NAAS_MASK	    0x00000040 /**< 1 = Not addr as slave */
#define XIIC_INTR_TX_HALF_MASK	0x00000080 /**< 1 = Tx FIFO half empty */

class XIIC
{
public:
	XIIC(volatile unsigned int * base_ptr = nullptr):base(base_ptr) {};
	~XIIC() {};

	bool Init(volatile unsigned int * base_addr) {
		base = base_addr;
		
		WriteReg(XIIC_RESETR_OFFSET, 0x0000000A); 
		MicroTimer::MicroDelay(20000);
		WriteReg(XIIC_RFD_REG_OFFSET, 15);
		WriteReg(XIIC_CR_REG_OFFSET, 0x00000002);

		unsigned int status = ReadReg(XIIC_SR_REG_OFFSET);
		if (status == (XIIC_SR_RX_FIFO_EMPTY_MASK | XIIC_SR_TX_FIFO_EMPTY_MASK)) {
			return true;
		}
		return false;
	}

	

	bool Write(
		unsigned char slv, 
		unsigned short addr, 
		unsigned char *buf, 
		unsigned char byteCount)
	{

		if (!byteCount) {
			return true;
		}

		while (IsBusBusy()) {
			MicroTimer::MicroDelay(1000);
		};

		memset(sendbuf, 0, BUF_SIZE * sizeof(unsigned short));

		sendbuf[0] = 0x100 | ((slv & 0x7F) << 1);
		sendbuf[1] = addr >> 8;
		sendbuf[2] = addr & 0xFF;

		for (size_t i = 0; i < byteCount; i++){
			sendbuf[3 + i] = buf[i];

			if (i == (byteCount - 1))
				sendbuf[3 + i] |= 0x200;
		}

		if (!Transmit(byteCount + 3))
			return false;

		return true;
	};

	bool Read(unsigned char slv,
		unsigned short addr,
		unsigned char *buf,
		unsigned char byteCount)
	{
		while (IsBusBusy()) {
			MicroTimer::MicroDelay(1000);
		};
		memset(recvbuf, 0, BUF_SIZE * sizeof(unsigned short));
		memset(sendbuf, 0, BUF_SIZE * sizeof(unsigned short));

		sendbuf[0] = 0x100 | ((slv & 0x7F) << 1);
		sendbuf[1] = addr >> 8;
		sendbuf[2] = 0x200 | addr & 0xFF;

		if (!Transmit(3))
			return false;

		while (IsBusBusy()) {
			MicroTimer::MicroDelay(1000);
		};

		sendbuf[0] = 0x100 | ((slv & 0x7F) << 1) | 0x1;
		sendbuf[1] = 0x200 | byteCount;

		if (!Transmit(2))
			return false;

		unsigned short index = 0;
		unsigned int   status;
		while (true){
			if (byteCount == index)
				break;

			status = ReadReg(XIIC_IISR_OFFSET);
			if (status & XIIC_INTR_ARB_LOST_MASK) {
				return false;
			}

			if (IsRxFifoEmpty()) {
				if (status & XIIC_INTR_TX_ERROR_MASK) {
					return false;  // 还未读取完就结束了
				}
				MicroTimer::MicroDelay(1000);
				continue;
			}

			recvbuf[index] = ReadReg(XIIC_DRR_REG_OFFSET);
			index++;
		}
		memcpy(buf, recvbuf, byteCount);
		return true;
	};


private:
	enum { BUF_SIZE = 512};

	unsigned int ReadReg (unsigned int offset) { return base[offset >> 2]; };
	void         WriteReg(unsigned int offset, unsigned int value) { base[offset >> 2] = value; };

	bool IsBusBusy() {
		return ((ReadReg(XIIC_SR_REG_OFFSET) & XIIC_SR_BUS_BUSY_MASK) == XIIC_SR_BUS_BUSY_MASK);
	};
	bool IsTxFifoEmpty() {
		return ((ReadReg(XIIC_SR_REG_OFFSET) & XIIC_SR_TX_FIFO_EMPTY_MASK) == XIIC_SR_TX_FIFO_EMPTY_MASK);
	};
	bool IsRxFifoEmpty() {
		return ((ReadReg(XIIC_SR_REG_OFFSET) & XIIC_SR_RX_FIFO_EMPTY_MASK) == XIIC_SR_RX_FIFO_EMPTY_MASK);
	};

	void IisrEnable(unsigned int status) {
		WriteReg(XIIC_DGIER_OFFSET, 0x80000000);
		WriteReg(XIIC_IIER_OFFSET, status);
	};

	bool Transmit(unsigned char count);


	volatile unsigned int * base;
	unsigned short recvbuf[BUF_SIZE];
	unsigned short sendbuf[BUF_SIZE];
};
