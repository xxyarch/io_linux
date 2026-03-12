#ifndef __PCIE3X_DRI_H__
#define __PCIE3X_DRI_H__

#include <linux/types.h>
#include <asm/ioctl.h>              // IOCTL macros

#ifdef __cplusplus
extern "C" {
#endif

#define CDEV_NAME  "pcie3x_card_cdev"

// #define PAGE_SHIFT                      12        //(PAGE_SIZE == 4*1024) <<12 --->  4*1024
#define CMD_GET_DMA_MEMORY              (0x40000)
#define CMD_GET_PCIE_BAR0               (0x10000)

/** 
 * ioctl命令
 */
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

// Checks that the given integer is a valid notification signal
#define VALID_NOTIFY_SIGNAL(signal) \
    (SIGRTMIN <= (signal) && (signal) <= SIGRTMAX)

// #ifdef CONFIG_ARCH_DMA_ADDR_T_64BIT   ---include/linux/types.h
// typedef u64 dma_addr_t;
// #else
// typedef u32 dma_addr_t;
// #endif
struct dma_meminfo{
	void	     *dma_virtual_addr;
	dma_addr_t	  dma_phy_addr;                       
    unsigned int  DMABufSize;
};
//#ifdef CONFIG_PHYS_ADDR_T_64BIT    ---include/linux/types.h
// typedef u64 phys_addr_t;
// #else
// typedef u32 phys_addr_t;
// #endif
// typedef phys_addr_t resource_size_t pci_resource_len;
struct pci_bar{
    resource_size_t resource_flags;
    resource_size_t resource_start;
    resource_size_t resource_end;
    resource_size_t resource_len;
    phys_addr_t *ioremap_addr;
    unsigned int numofbar;
};

struct pcie3x_priv{
    unsigned int vendorID;
    unsigned int deviceID;
    unsigned int subsystem_vendorID;
    unsigned int subsystem_deviceID;
    unsigned int revision;
    
    struct pci_dev *p_pdev;
    unsigned int bar_num;
    struct pci_bar *pcie_bar;
    struct dma_meminfo dma_mem;
    volatile unsigned int dma_empty;
    unsigned int blk_delay;
    int fpga_addr_old;
    
    char cdev_name[25];
    dev_t  devid;
    struct class *dev_class;
    struct device *device;
    struct cdev chrdev;

    struct workqueue_struct *pcie3x_queue;
    struct work_struct pcie3x_work;

    spinlock_t pcie3x_lock;
    int notify_signal;
    struct task_struct *process;
    int sig_int;
};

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

	unsigned long long dma_phy_addr;
	unsigned int dma_len;
	unsigned long dma_bitWidth;
	void* pcie_bar0_phy_addr;
	unsigned long pcie_bar0_len;
    
};

int pcie3x_card_alloc_dma_buf(struct pcie3x_priv *priv, unsigned int uDMABUFLength, unsigned int uBitWidth);
void pcie3x_card_free_dma_buf(struct pcie3x_priv *priv);

#ifdef __cplusplus
}
#endif

#endif /* __PCIE3X_DRI_H__ */

#if 0
struct pci_dev {
	struct list_head bus_list;	/* node in per-bus list */
	struct pci_bus	*bus;		/* bus this device is on */
	struct pci_bus	*subordinate;	/* bus this device bridges to */

	void		*sysdata;	/* hook for sys-specific extension */
	struct proc_dir_entry *procent;	/* device entry in /proc/bus/pci */
	struct pci_slot	*slot;		/* Physical slot this device is in */

	unsigned int	devfn;		/* encoded device & function index */
	unsigned short	vendor;
	unsigned short	device;
	unsigned short	subsystem_vendor;
	unsigned short	subsystem_device;
	unsigned int	class;		/* 3 bytes: (base,sub,prog-if) */
	u8		revision;	/* PCI revision, low byte of class word */
	u8		hdr_type;	/* PCI header type (`multi' flag masked out) */
#ifdef CONFIG_PCIEAER
	u16		aer_cap;	/* AER capability offset */
#endif
	u8		pcie_cap;	/* PCIe capability offset */
	u8		msi_cap;	/* MSI capability offset */
	u8		msix_cap;	/* MSI-X capability offset */
	u8		pcie_mpss:3;	/* PCIe Max Payload Size Supported */
	u8		rom_base_reg;	/* which config register controls the ROM */
	u8		pin;		/* which interrupt pin this device uses */
	u16		pcie_flags_reg;	/* cached PCIe Capabilities Register */
	unsigned long	*dma_alias_mask;/* mask of enabled devfn aliases */

	struct pci_driver *driver;	/* which driver has allocated this device */
	u64		dma_mask;	/* Mask of the bits of bus address this
					   device implements.  Normally this is
					   0xffffffff.  You only need to change
					   this if your device has broken DMA
					   or supports 64-bit transfers.  */

	struct device_dma_parameters dma_parms;

	pci_power_t     current_state;  /* Current operating state. In ACPI-speak,
					   this is D0-D3, D0 being fully functional,
					   and D3 being off. */
	u8		pm_cap;		/* PM capability offset */
	unsigned int	pme_support:5;	/* Bitmask of states from which PME#
					   can be generated */
	unsigned int	pme_poll:1;	/* Poll device's PME status bit */
	unsigned int	d1_support:1;	/* Low power state D1 is supported */
	unsigned int	d2_support:1;	/* Low power state D2 is supported */
	unsigned int	no_d1d2:1;	/* D1 and D2 are forbidden */
	unsigned int	no_d3cold:1;	/* D3cold is forbidden */
	unsigned int	bridge_d3:1;	/* Allow D3 for bridge */
	unsigned int	d3cold_allowed:1;	/* D3cold is allowed by user */
	unsigned int	mmio_always_on:1;	/* disallow turning off io/mem
						   decoding during bar sizing */
	unsigned int	wakeup_prepared:1;
	unsigned int	runtime_d3cold:1;	/* whether go through runtime
						   D3cold, not set for devices
						   powered on/off by the
						   corresponding bridge */
	unsigned int	ignore_hotplug:1;	/* Ignore hotplug events */
	unsigned int	hotplug_user_indicators:1; /* SlotCtl indicators
						      controlled exclusively by
						      user sysfs */
	unsigned int	d3_delay;	/* D3->D0 transition time in ms */
	unsigned int	d3cold_delay;	/* D3cold->D0 transition time in ms */

#ifdef CONFIG_PCIEASPM
	struct pcie_link_state	*link_state;	/* ASPM link state */
#endif

	pci_channel_state_t error_state;	/* current connectivity state */
	struct	device	dev;		/* Generic device interface */

	int		cfg_size;	/* Size of configuration space */

	/*
	 * Instead of touching interrupt line and base address registers
	 * directly, use the values stored here. They might be different!
	 */
	unsigned int	irq;
	struct resource resource[DEVICE_COUNT_RESOURCE]; /* I/O and memory regions + expansion ROMs */

	bool match_driver;		/* Skip attaching driver */
	/* These fields are used by common fixups */
	unsigned int	transparent:1;	/* Subtractive decode PCI bridge */
	unsigned int	multifunction:1;/* Part of multi-function device */
	/* keep track of device state */
	unsigned int	is_added:1;
	unsigned int	is_busmaster:1; /* device is busmaster */
	unsigned int	no_msi:1;	/* device may not use msi */
	unsigned int	no_64bit_msi:1; /* device may only use 32-bit MSIs */
	unsigned int	block_cfg_access:1;	/* config space access is blocked */
	unsigned int	broken_parity_status:1;	/* Device generates false positive parity */
	unsigned int	irq_reroute_variant:2;	/* device needs IRQ rerouting variant */
	unsigned int	msi_enabled:1;
	unsigned int	msix_enabled:1;
	unsigned int	ari_enabled:1;	/* ARI forwarding */
	unsigned int	ats_enabled:1;	/* Address Translation Service */
	unsigned int	pasid_enabled:1;	/* Process Address Space ID */
	unsigned int	pri_enabled:1;		/* Page Request Interface */
	unsigned int	is_managed:1;
	unsigned int    needs_freset:1; /* Dev requires fundamental reset */
	unsigned int	state_saved:1;
	unsigned int	is_physfn:1;
	unsigned int	is_virtfn:1;
	unsigned int	reset_fn:1;
	unsigned int    is_hotplug_bridge:1;
	unsigned int	is_thunderbolt:1; /* Thunderbolt controller */
	unsigned int    __aer_firmware_first_valid:1;
	unsigned int	__aer_firmware_first:1;
	unsigned int	broken_intx_masking:1; /* INTx masking can't be used */
	unsigned int	io_window_1k:1;	/* Intel P2P bridge 1K I/O windows */
	unsigned int	irq_managed:1;
	unsigned int	has_secondary_link:1;
	unsigned int	non_compliant_bars:1;	/* broken BARs; ignore them */
	unsigned int	is_probed:1;		/* device probing in progress */
	pci_dev_flags_t dev_flags;
	atomic_t	enable_cnt;	/* pci_enable_device has been called */

	u32		saved_config_space[16]; /* config space saved at suspend time */
	struct hlist_head saved_cap_space;
	struct bin_attribute *rom_attr; /* attribute descriptor for sysfs ROM entry */
	int rom_attr_enabled;		/* has display of the rom attribute been enabled? */
	struct bin_attribute *res_attr[DEVICE_COUNT_RESOURCE]; /* sysfs file for resources */
	struct bin_attribute *res_attr_wc[DEVICE_COUNT_RESOURCE]; /* sysfs file for WC mapping of resources */

#ifdef CONFIG_PCIE_PTM
	unsigned int	ptm_root:1;
	unsigned int	ptm_enabled:1;
	u8		ptm_granularity;
#endif
#ifdef CONFIG_PCI_MSI
	const struct attribute_group **msi_irq_groups;
#endif
	struct pci_vpd *vpd;
#ifdef CONFIG_PCI_ATS
	union {
		struct pci_sriov *sriov;	/* SR-IOV capability related */
		struct pci_dev *physfn;	/* the PF this VF is associated with */
	};
	u16		ats_cap;	/* ATS Capability offset */
	u8		ats_stu;	/* ATS Smallest Translation Unit */
	atomic_t	ats_ref_cnt;	/* number of VFs with ATS enabled */
#endif
#ifdef CONFIG_PCI_PRI
	u32		pri_reqs_alloc; /* Number of PRI requests allocated */
#endif
#ifdef CONFIG_PCI_PASID
	u16		pasid_features;
#endif
	phys_addr_t rom; /* Physical address of ROM if it's not from the BAR */
	size_t romlen; /* Length of ROM if it's not from the BAR */
	char *driver_override; /* Driver name to force a match */

	unsigned long priv_flags; /* Private flags for the pci driver */
};
#endif