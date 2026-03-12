#include <linux/io.h>
#include <linux/errno.h>
#include <linux/init.h>
#include <linux/ioport.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/pci.h>
#include <linux/dma-mapping.h>
#include <linux/interrupt.h>
#include <linux/kfifo.h>
#include <linux/delay.h>
#include <linux/slab.h>
#include <linux/version.h>
#include <linux/sched.h>
#include <linux/signal.h>
#include <linux/sched/signal.h>
#include <linux/spinlock.h>

#include <linux/fs.h>
// #include <linux/mm_types.h>
#include <linux/uaccess.h>
#include <linux/cdev.h>
//#include <linux/device.h>
//#include <asm/uaccess.h>
//#include <linux/ioctl.h>
//#include <linux/of_device.h>


#include "./pcie3x_dri.h"

#define DRV_NAME            "pcie3x_card_dri"
#define BAR_NUM             (1)   //实际是BAR0
#define PCIE3X_BLK_DELAY    (0)

static int minor_num = 0;
static int minor_count = 1;

int pcie3x_card_cdev_open(struct inode *inode, struct file *file)
{
    struct pcie3x_priv *priv = NULL;

    priv = container_of(inode->i_cdev, struct pcie3x_priv, chrdev);
    if(!priv){
        printk("pcie3x_card_cdev_open() find priv failed!\n");
        return -1;
    }

    file->private_data = priv;

    return 0;
}

int pcie3x_card_cdev_close(struct inode *inode, struct file *file)
{
    file->private_data = NULL;
    return 0;
}

static long pcie3x_card_cdev_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    struct pcie3x_priv *priv = (struct pcie3x_priv *)file->private_data;
    struct ioctl_args *args;
    struct pci_bar *p_pci_bar;
    int ret=0;

    args = kzalloc(sizeof(struct ioctl_args), GFP_KERNEL);
    if(!args){
        printk(KERN_DEBUG "kzalloc args error!\n");
        ret = -1;
        goto error;
    }

    ret = copy_from_user(args, (const void __user *)arg, sizeof(struct ioctl_args));
    if(ret){
        printk(KERN_DEBUG "copy_from_user() is not complate\n");
        goto err_kfree;
    }

    p_pci_bar = priv->pcie_bar;

    switch (cmd)
    {
    case REG_R32:
        args->reg_value = ioread32((void *)((p_pci_bar->ioremap_addr)+(args->reg_offset)));
#ifdef PCIE_DEBUG
        printk(KERN_DEBUG "read  0x%x : 0x%x\n", args->reg_offset*4, args->reg_value);
#endif	
        ret = copy_to_user((void __user *)arg, args, sizeof(struct ioctl_args));
        if(ret){
            printk(KERN_DEBUG "REG_R32 copy_to_user() is not complate\n");
            ret = -1;
        }
        break;
    case REG_W32:
        iowrite32(args->reg_value, (void *)(((p_pci_bar)->ioremap_addr)+(args->reg_offset)));
#ifdef PCIE_DEBUG
        printk(KERN_DEBUG "write 0x%x : 0x%x\n", args->reg_offset*4, args->reg_value);
#endif
        break;
    case READ_ID:
        args->devid.VendorID = priv->vendorID;
        args->devid.DeviceID = priv->deviceID;
        args->devid.RevisionID = priv->revision;
        printk("vendorID 0x%x deviceID 0x%x revision 0x%x\n", priv->vendorID, priv->deviceID, priv->revision);
        ret = copy_to_user((void __user *)arg, args, sizeof(struct ioctl_args));
        if(ret){
            printk(KERN_DEBUG "READ_ID copy_to_user() is not complate\n");
            ret = -1;
        }
        break;
    case SET_SIGNAL:
        // Verify the signal is a real-time one
        printk(KERN_DEBUG "Verify the signal is a real-time one.\n");
        if (!VALID_NOTIFY_SIGNAL(args->signal)) {
            printk(KERN_DEBUG "Invalid signal %d.\n", args->signal);
            printk(KERN_DEBUG "You must specify one of the POSIX real-time signals.\n");
            return -EINVAL;
        }
        printk(KERN_DEBUG "Verify the signal OK.\n");
        printk(KERN_DEBUG "Set signal.\n");
        priv->notify_signal = args->signal;
        priv->process = get_current();
        break;
    case DEL_SIGNAL:
        printk(KERN_DEBUG "Del signal.\n");
        priv->notify_signal = 0;
        break;
    case GET_PCIE_BAR0_PHY_ADDR:
        printk(KERN_DEBUG "Get pcie_bar0_addr.\n");
        args->pcie_bar0_phy_addr = (void *)priv->pcie_bar->resource_start;
        args->pcie_bar0_len = priv->pcie_bar->resource_len;
        //printk(KERN_DEBUG "Get pcie_bar0_addr.0x%x 0x%p\n",args->pcie_bar0_phy_addr,args->pcie_bar0_phy_addr);
        ret = copy_to_user((void __user *)arg, args, sizeof(struct ioctl_args));
        if(ret){
            printk(KERN_DEBUG "GET_PCIE_BAR0_PHY_ADDR copy_to_user() is not complate\n");
            ret = -1;
        }
        break;
    case GET_PCIE_BAR0_PHY_ADDR_LEN:
        printk(KERN_DEBUG "Get pcie_bar_phy0_addr_len.\n");
        args->pcie_bar0_len = (unsigned long long)priv->pcie_bar->resource_len;       
        ret = copy_to_user((void __user *)arg, args, sizeof(struct ioctl_args));
        if(ret){
            printk(KERN_DEBUG "GET_PCIE_BAR0_PHY_ADDR_LEN copy_to_user() is not complate\n");
            ret = -1;
        }
        break;
    case SET_PCIE_DMA_PHY_ADDR:
        printk(KERN_DEBUG "Set pcie_dma_phy_addr.\n");
        ret = pcie3x_card_alloc_dma_buf(priv, args->dma_len, args->dma_bitWidth);
        if(0 != ret){
            printk(KERN_DEBUG "SET_PCIE_DMA_PHY_ADDR pcie3x_card_alloc_dma_buf is not complate\n");
            ret = -1;
            break;
        }
        args->dma_phy_addr = priv->dma_mem.dma_phy_addr;
        ret = copy_to_user((void __user *)arg, args, sizeof(struct ioctl_args));
        if(ret){
            printk(KERN_DEBUG "SET_PCIE_DMA_PHY_ADDR copy_to_user() is not complate\n");
            ret = -1;
        }
        break;
    case GET_PCIE_DMA_PHY_ADDR:
        printk(KERN_DEBUG "Get pcie_dma_phy_addr.\n");
        args->dma_phy_addr = (unsigned long long)priv->dma_mem.dma_phy_addr;
        args->dma_len = priv->dma_mem.DMABufSize;
        ret = copy_to_user((void __user *)arg, args, sizeof(struct ioctl_args));
        if(ret){
            printk(KERN_DEBUG "GET_PCIE_DMA_PHY_ADDR copy_to_user() is not complate\n");
            ret = -1;
        }
        break;
    default:
        printk(KERN_DEBUG "pcie3x_ioctl default\n");
        break;
    }

err_kfree:
    if(args)
        kfree(args);
error:
    return ret;
}
static int pcie3x_card_cdev_mmap(struct file *filep,struct vm_area_struct *vmp)
{
    int result = -1;
    long lLength = vmp->vm_end - vmp->vm_start;
    struct pcie3x_priv *priv = (struct pcie3x_priv *)filep->private_data;
    vmp->vm_pgoff = vmp->vm_pgoff<<12;
    printk(KERN_DEBUG "vm_start is 0x%lx\r\n",vmp->vm_start);
    printk(KERN_DEBUG "vm_end is 0x%lx\r\n",vmp->vm_end);
    printk(KERN_DEBUG "vm_flags is 0x%lx\r\n",vmp->vm_flags);
    printk(KERN_DEBUG "vm_pgoff is 0x%lx\r\n",vmp->vm_pgoff);//mmap last cs

    switch(vmp->vm_pgoff)
    {
        case CMD_GET_DMA_MEMORY:
#if (defined pgprot_dmacoherent )
            vmp->vm_page_prot = pgprot_dmacoherent(vmp->vm_page_prot);
#else
            vmp->vm_page_prot = pgprot_noncached(vmp->vm_page_prot);
#endif
            printk("priv->dma_mem.dma_phy_addr is 0x%llx\r\n",priv->dma_mem.dma_phy_addr);
            result = remap_pfn_range(vmp,vmp->vm_start,(priv->dma_mem.dma_phy_addr)>>12,lLength,vmp->vm_page_prot);
            if(0 > result)
            {
                printk("Mmap dma failed\n");
            }
            break;
        case CMD_GET_PCIE_BAR0:
            vmp->vm_page_prot = pgprot_noncached(vmp->vm_page_prot);//cache update to phy addr 
            printk("priv->pcie_bar->resource_start is 0x%llx\r\n",priv->pcie_bar->resource_start);
            result = remap_pfn_range(vmp,vmp->vm_start,(priv->pcie_bar->resource_start >> PAGE_SHIFT),lLength,vmp->vm_page_prot);
            if(0 > result)
            {
                printk("Mmap pcie_bar0 failed\n");
            }
            break;
        default:
            printk("mmap cmd not defined\r\n");   
            break;
    }
    printk("result is 0x%x\r\n",result);//mmap last cs
    return result;
}

static const struct file_operations pcie3x_card_ops = {
    .owner          = THIS_MODULE,
    .open           = pcie3x_card_cdev_open,
    .release        = pcie3x_card_cdev_close,
    .unlocked_ioctl = pcie3x_card_cdev_ioctl,
    .mmap           = pcie3x_card_cdev_mmap,
};

static char *my_devnode(struct device *dev, umode_t *mode)
{
    if(mode != NULL){
        printk(KERN_DEBUG "my_devnode %X\r\n", *mode);
        *mode = 0666;
        printk(KERN_DEBUG "my_devnode %X\r\n", *mode);
    }

    return kasprintf(GFP_KERNEL,"%s",dev_name(dev));
}

static int pcie3x_card_cdev_init(struct pcie3x_priv *priv)
{
    int rc;
    static int index = 0;

    printk(KERN_DEBUG "pcie3x_card_cdev_init!\r\n");
    
    sprintf(priv->cdev_name, "%s%d", CDEV_NAME, index);
    printk(KERN_DEBUG "create cdev_name: %s\n", priv->cdev_name);

    rc = alloc_chrdev_region(&priv->devid, minor_num, minor_count, priv->cdev_name);
    printk(KERN_DEBUG "priv->devid is %d\n",priv->devid);
    if (rc < 0) {
        printk(KERN_DEBUG "Unable to allocate character device region.\n");
        goto ret;
    }

    priv->dev_class = class_create(THIS_MODULE, priv->cdev_name);
    if (IS_ERR(priv->dev_class)) {
        printk(KERN_DEBUG "Unable to create a device class.\n");
        rc = PTR_ERR(priv->dev_class);
        goto free_chrdev_region;
    }

    priv->dev_class->devnode=my_devnode;

    priv->device = device_create(priv->dev_class, NULL, priv->devid, NULL, priv->cdev_name);
    if (IS_ERR(priv->device)) {
        printk(KERN_DEBUG "Unable to create a device.\n");
        rc = PTR_ERR(priv->device);
        goto class_cleanup;
    }

    cdev_init(&priv->chrdev, &pcie3x_card_ops);
    rc = cdev_add(&priv->chrdev, priv->devid, minor_count);
    if (rc < 0) {
        printk(KERN_DEBUG "Unable to add a character device.\n");
        goto device_cleanup;
    }

    index++;
    return 0;

device_cleanup:
    device_destroy(priv->dev_class, priv->devid);
class_cleanup:
    class_destroy(priv->dev_class);
free_chrdev_region:
    unregister_chrdev_region(priv->devid, minor_count);
ret:
    return rc;
}

static void pcie3x_card_cdev_exit(struct pcie3x_priv *priv)
{
    printk(KERN_DEBUG "pcie3x_card_cdev_exit()!\n");
    printk(KERN_DEBUG "destroy cdev_name: %s\n", priv->cdev_name);
    //printk(KERN_DEBUG "cdev_del()\n");
    cdev_del(&priv->chrdev);
    //printk(KERN_DEBUG "device_destroy()\n");
    device_destroy(priv->dev_class, priv->devid);
    //printk(KERN_DEBUG "class_destroy()\n");
    class_destroy(priv->dev_class);
    //printk(KERN_DEBUG "unregister_chrdev_region()\n");
    unregister_chrdev_region(priv->devid, minor_count);
    //printk(KERN_DEBUG "pcie3x_card_cdev_exit() Exit\n");
}

////////////////////////////////////////////////////////////////////////////////////////////

int pcie3x_card_alloc_dma_buf(struct pcie3x_priv *priv, unsigned int uDMABUFLength, unsigned int uBitWidth)
{
    int ret = 0;
    unsigned long dma_mask;
    //phys_addr_t *dma_ioremap_addr; 
    dma_mask = DMA_BIT_MASK(uBitWidth);
    if(priv->dma_mem.dma_virtual_addr){
        if((priv->dma_mem.DMABufSize >= uDMABUFLength) && (!(priv->dma_mem.dma_phy_addr >> uBitWidth))){
            return 0;
        }
        pcie3x_card_free_dma_buf(priv);
    }

    ret = dma_set_coherent_mask(&priv->p_pdev->dev, dma_mask);
    if (ret < 0) {
        printk(KERN_DEBUG "Unable to set the DMA coherent mask.\n");
        ret = -1;
        goto error;
    }

    /* Allocate space for DMA descriptors */
    priv->dma_mem.DMABufSize = uDMABUFLength;
    priv->dma_mem.dma_virtual_addr = dma_alloc_coherent(
        &priv->p_pdev->dev, 
        (priv->dma_mem.DMABufSize)*sizeof(unsigned char), 
        &priv->dma_mem.dma_phy_addr, 
        GFP_KERNEL
    );
    if((priv->dma_mem.dma_virtual_addr == NULL) || (priv->dma_mem.dma_phy_addr == 0)){
        printk(KERN_DEBUG "dma buf malloc failed!\n");
        ret = -2;
        goto error;
    }
    printk(KERN_DEBUG "Alloc DMA buf: \n");
    printk(KERN_DEBUG "  dma_virtual_addr: 0x%p\n", priv->dma_mem.dma_virtual_addr);
    printk(KERN_DEBUG "  dma_phy_addr: 0x%016llx\n", priv->dma_mem.dma_phy_addr);
    printk(KERN_DEBUG "  dma_buf_size: %d\n", priv->dma_mem.DMABufSize);
//////////////ioremap_test////////////////
    printk(KERN_DEBUG "w dma 1 \n");
    iowrite32(0, (void *)(priv->dma_mem.dma_virtual_addr));
    memset(priv->dma_mem.dma_virtual_addr,0,0x4000);
    printk(KERN_DEBUG "w dma 2 \n");
error:
    return ret;
}

void pcie3x_card_free_dma_buf(struct pcie3x_priv *priv)
{
    printk(KERN_DEBUG "pcie3x_card_free_dma_buf() Enter\n");
    
    /* if(priv->test_mem.dma_virtual_addr){
        printk(KERN_DEBUG "  free test_mem buf\n");
        kfree(priv->test_mem.dma_virtual_addr);
        priv->test_mem.dma_virtual_addr = NULL;
    } */
    if(priv->dma_mem.dma_virtual_addr && priv->dma_mem.dma_phy_addr){
        printk(KERN_DEBUG "  free dma_mem buf\n");
        dma_free_coherent(
            &priv->p_pdev->dev, 
            priv->dma_mem.DMABufSize, 
            priv->dma_mem.dma_virtual_addr, 
            priv->dma_mem.dma_phy_addr
        );
        priv->dma_mem.dma_virtual_addr = NULL;
        priv->dma_mem.DMABufSize = 0;
        priv->dma_mem.dma_phy_addr = 0;
    }

    //printk(KERN_DEBUG "pcie3x_card_free_dma_buf() Exit\n");
}

////////////////////////////////////////////////////////////////////////////////////////////




/////////////////////////////////////////////////////////////////////////////////////////////

static int pcie3x_card_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
    int i=0;
    int ret=0;
    struct pcie3x_priv *pcie_priv = NULL;
    struct pci_bar *p_pci_bar = NULL;
    

    printk(KERN_DEBUG "pcie3x_card_probe()!\n");
    printk(KERN_DEBUG "vendorID: 0x%x \ndeviceID: 0x%x \nsubsystem_vendor: 0x%x \nsubsystem_device: 0x%x \nrevision: 0x%x\n", 
        pdev->vendor, 
        pdev->device, 
        pdev->subsystem_vendor, 
        pdev->subsystem_device, 
        pdev->revision
    );

    pcie_priv = (struct pcie3x_priv *)kzalloc(sizeof(struct pcie3x_priv), GFP_KERNEL);
    if(pcie_priv == NULL){
        printk(KERN_DEBUG "kmalloc struct dmaof_priv error!\n");
        ret = -ENOMEM;
        goto error;
    }
    memset(pcie_priv, 0, sizeof(struct pcie3x_priv));
    pcie_priv->p_pdev = pdev;
    pcie_priv->vendorID = pdev->vendor;
    pcie_priv->deviceID = pdev->device;
    pcie_priv->subsystem_vendorID = pdev->subsystem_vendor;
    pcie_priv->subsystem_deviceID = pdev->subsystem_device;
    pcie_priv->revision = pdev->revision;

    pcie_priv->pcie_bar = kzalloc(BAR_NUM*sizeof(struct pci_bar), GFP_KERNEL);
    if(!pcie_priv->pcie_bar){
        printk(KERN_DEBUG "Failed to kzalloc PCI bar space\n");
		goto err_kfree_priv;
    }

    ret = pci_enable_device(pdev);
	if (ret) {
		printk(KERN_DEBUG "Failed to enable PCI device\n");
		goto err_kfree_bar;
	}
    
    ret = pci_request_regions(pdev, DRV_NAME);
    if (ret) {
		printk(KERN_DEBUG "Unable to obtain PCI resources\n");
		goto err_disable_device;
	}
    pci_set_master(pdev);

    /* pci_read_config_byte(pdev, 0x00, &val);
    printk(KERN_DEBUG "pci_read_config_byte() val = 0x%x\n", val); */

// int pci_read_config_byte(const struct pci_dev *dev, int where, u8 *val);
// int pci_read_config_word(const struct pci_dev *dev, int where, u16 *val);
// int pci_read_config_dword(const struct pci_dev *dev, int where, u32 *val);
// int pci_write_config_byte(const struct pci_dev *dev, int where, u8 val);
// int pci_write_config_word(const struct pci_dev *dev, int where, u16 val);
// int pci_write_config_dword(const struct pci_dev *dev, int where, u32 val);

    p_pci_bar = pcie_priv->pcie_bar;
    for(i=0; ;i++){
        p_pci_bar->resource_len = pci_resource_len(pdev, i);        //单位Byte//根据宏定义确定是否为64位typedef phys_addr_t resource_size_t pci_resource_len;
        if(p_pci_bar->resource_len){
            p_pci_bar->resource_flags = pci_resource_flags(pdev, i);
            p_pci_bar->resource_start = pci_resource_start(pdev, i);
            p_pci_bar->resource_end   = pci_resource_end(pdev, i);
            p_pci_bar->ioremap_addr = (phys_addr_t *)ioremap(p_pci_bar->resource_start, p_pci_bar->resource_len);
            p_pci_bar->numofbar = i;
            printk(KERN_DEBUG "numofbar=0x%x \nresource_start=0x%llx \nresource_end=0x%llx \nresource_len=0x%llx \nioremap_addr=0x%p\n", 
                p_pci_bar->numofbar, 
                p_pci_bar->resource_start, 
                p_pci_bar->resource_end, 
                p_pci_bar->resource_len, 
                p_pci_bar->ioremap_addr
            );
            p_pci_bar++;
            pcie_priv->bar_num++;
        }
        if((pcie_priv->bar_num==BAR_NUM)||(i>=100)){
            break;
        }
    }
    if(pcie_priv->bar_num!=BAR_NUM)
        printk(KERN_DEBUG "Failed to fetch bar of number of %d , pcie_priv->bar_num=%d\n", BAR_NUM, pcie_priv->bar_num);

    /* printk(KERN_DEBUG "pcie_priv: \nnumofbar=0x%x \nresource_start=0x%x \nresource_end=0x%x \nresource_len=0x%x \nioremap_addr=0x%p\n", 
        pcie_priv->pcie_bar->numofbar, 
        pcie_priv->pcie_bar->resource_start, 
        pcie_priv->pcie_bar->resource_end, 
        pcie_priv->pcie_bar->resource_len, 
        pcie_priv->pcie_bar->ioremap_addr
    ); */

    if (ret){
        printk(KERN_DEBUG "Unable to allocate interrupt, err=%d", ret);
        goto err_iounmap;

    }
    /* Configure DMA attributes. */
	if (pci_set_dma_mask(pdev, DMA_BIT_MASK(64))) {
		ret = pci_set_dma_mask(pdev, DMA_BIT_MASK(32));
		if (ret) {
            printk(KERN_DEBUG "Unable to set DMA mask");
			goto err_iounmap;
		}
		if (pci_set_consistent_dma_mask(pdev, DMA_BIT_MASK(32)))
        {
            ;
        }
			printk(KERN_DEBUG "Unable to set consistent DMA mask");
	} else {
		ret = pci_set_consistent_dma_mask(pdev, DMA_BIT_MASK(64));
		// if (ret)
			printk(KERN_DEBUG "Unable to set consistent DMA mask");
	}

    ret = pcie3x_card_cdev_init(pcie_priv);
    if (ret) {
        goto err_iounmap;
    }
    //spin_lock_init(&pcie_priv->pcie3x_lock);
    dev_set_drvdata(&pdev->dev, pcie_priv);
    return 0;


err_iounmap:
    p_pci_bar = pcie_priv->pcie_bar;
    for(i=0;i<pcie_priv->bar_num;i++){
        if(p_pci_bar->ioremap_addr){
            iounmap(p_pci_bar->ioremap_addr);
            p_pci_bar->ioremap_addr = NULL;
        }
        p_pci_bar++;
    }
//err_clear_master:
    pci_clear_master(pdev);
//err_release_regions:
	pci_release_regions(pdev);
err_disable_device:
	pci_disable_device(pdev);
err_kfree_bar:
    if(pcie_priv->pcie_bar){
        kfree(pcie_priv->pcie_bar);
        pcie_priv->pcie_bar = NULL;
    }
err_kfree_priv:
    if(pcie_priv){
        kfree(pcie_priv);
        pcie_priv = NULL;
    }
error:
    printk(KERN_DEBUG "pcie3x_card_probe() exit err=0x%x", ret);
    return ret;
}
static void pcie3x_card_remove(struct pci_dev *pdev)
{
    int i;
    struct pcie3x_priv *pcie_priv = NULL;
    struct pci_bar *p_pci_bar;

    printk(KERN_DEBUG "pcie3x_card_remove Enter\n");

    pcie_priv = dev_get_drvdata(&pdev->dev);
    if(!pcie_priv){
        ;
        printk(KERN_DEBUG "remove() err - pcie_priv is NULL\n");
        // goto error;
    }

    pcie3x_card_cdev_exit(pcie_priv);
    pcie3x_card_free_dma_buf(pcie_priv);
    printk(KERN_DEBUG "remove - iounmap()\n");
    p_pci_bar = pcie_priv->pcie_bar;
    for(i=0;i<pcie_priv->bar_num;i++){
        if(p_pci_bar->ioremap_addr){
            iounmap(p_pci_bar->ioremap_addr);
            p_pci_bar->ioremap_addr = NULL;
        }
        p_pci_bar++;
    }
	
    printk(KERN_DEBUG "remove - pci_clear_master()\n");
    pci_clear_master(pcie_priv->p_pdev);
    printk(KERN_DEBUG "remove - pci_release_regions()\n");
    pci_release_regions(pcie_priv->p_pdev);
    printk(KERN_DEBUG "remove - pci_disable_device()\n");
	pci_disable_device(pcie_priv->p_pdev);

    printk(KERN_DEBUG "remove - kfree()\n");
    if(pcie_priv->pcie_bar){
        kfree(pcie_priv->pcie_bar);
        pcie_priv->pcie_bar = NULL;
    }
    if(pcie_priv){
        kfree(pcie_priv);
        pcie_priv = NULL;
    }

// error:
    printk(KERN_DEBUG "pcie3x_card_remove Exit\n");
}

static const struct pci_device_id pcie3x_card_tbl[] = {
	{ PCI_DEVICE(0x5754, 0x4344) },
	{ 0, }	/* terminate list */
};

MODULE_DEVICE_TABLE(pci, pcie3x_card_tbl);

static struct pci_driver pcie3x_card_driver = {
	.name		= DRV_NAME,
	.id_table	= pcie3x_card_tbl,
	.probe		= pcie3x_card_probe,
	.remove		= pcie3x_card_remove,
};

module_pci_driver(pcie3x_card_driver);

MODULE_LICENSE("GPL");
