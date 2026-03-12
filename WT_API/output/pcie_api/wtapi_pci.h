#ifndef __WTAPI_PCI_H__
#define __WTAPI_PCI_H__

#ifdef __cplusplus
extern "C" {
#endif

#define CDEV_NAME  "pcie3x_card_cdev"
#define CDEV_PATH  ("/dev/" CDEV_NAME)

#define DEV_MEM    "/dev/mem"

#define nMaxDevice   (8)

#define PAGE_SHIFT                   12        //(PAGE_SIZE == 4*1024) <<12 --->  4*1024
#define CMD_GET_DMA_MEMORY           (0x40000)
#define CMD_GET_PCIE_BAR0            (0x10000)

 /*ioctl*/
#define REG_R32                      (0x10)
#define REG_W32                      (0x11)
#define READ_ID                      (0x12)

#define SET_SIGNAL                   (0x13)
#define DEL_SIGNAL                   (0x14)
#define COPY_DMA_USER                (0x15)

#define GET_PCIE_BAR0_PHY_ADDR       (0x16)
#define GET_PCIE_BAR0_PHY_ADDR_LEN   (0x17)
#define SET_PCIE_DMA_PHY_ADDR        (0x18)
#define GET_PCIE_DMA_PHY_ADDR        (0x19)


struct dev_id{
    unsigned int VendorID;
	unsigned int DeviceID;
	unsigned int RevisionID;
};

struct ioctl_args{
	//REG read write
    unsigned long reg_offset;
    unsigned long reg_value;
	//copy to user 
    void *       user_addr;
    unsigned int dma_off;
	unsigned int cp_size;
	//int or other sig
    int signal;
    struct dev_id devid;
    //dma
	unsigned long long dma_phy_addr;
	unsigned long dma_len;
	unsigned long dma_bitWidth;
    //pcie_bar0
	void* pcie_bar0_phy_addr;
	unsigned long pcie_bar0_len;   
};


#ifdef __cplusplus
}
#endif

#endif