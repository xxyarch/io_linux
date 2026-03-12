#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h> 
#include <signal.h>
#include <pthread.h>
#include "wtapi_lowlevel.h"

#include "wtapi_pci.h"

//设计最多8个PCIE_AFDX卡同时工作
int pcie3x_fd[nMaxDevice] = { 0, 0, 0, 0,
                              0, 0, 0, 0 };
struct dev_id api_dev_id[nMaxDevice];
void *	pcie_bar_addr[nMaxDevice][6] = {
    {NULL, NULL, NULL, NULL, NULL, NULL},
    {NULL, NULL, NULL, NULL, NULL, NULL},
    {NULL, NULL, NULL, NULL, NULL, NULL},
    {NULL, NULL, NULL, NULL, NULL, NULL},
    {NULL, NULL, NULL, NULL, NULL, NULL},
    {NULL, NULL, NULL, NULL, NULL, NULL},
    {NULL, NULL, NULL, NULL, NULL, NULL},
    {NULL, NULL, NULL, NULL, NULL, NULL}
};

unsigned int pcie_bar_len[nMaxDevice][6] = {
    {0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0}
};

void *	wt_dma_addr[nMaxDevice] = {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL};
unsigned int	wt_dma_len[nMaxDevice] = {0, 0, 0, 0, 0, 0, 0, 0};

//按nDevIdx获取PCIE设备ID，包含VendorID，DeviceID，RevisionID
static int WTdriver_Read_Devid(int nDevIdx, struct dev_id *id)
{
    int ret = 0;
    struct ioctl_args args;

    memset(&args, 0, sizeof(args));

    if(nDevIdx >= nMaxDevice){
        printf("assign DevId out of range\n");
        return WT_UNSUCCESS;
    }
    if(pcie3x_fd[nDevIdx]){
        ret = ioctl(pcie3x_fd[nDevIdx], READ_ID, (unsigned long)&args);
        if(!ret){
            id->VendorID = args.devid.VendorID;
            id->DeviceID = args.devid.DeviceID;
            id->RevisionID = args.devid.RevisionID;
        }
    }
    return WT_SUCCESS;
}

PVOID Wtdriver_Memory_Map(UINT nDevIdx, UINT PCI_BAR)
{
    int ret = 0;
    PVOID ptr = NULL;
    struct ioctl_args args;

    if((nDevIdx>nMaxDevice)|| (pcie3x_fd[nDevIdx] == 0)||(PCI_BAR>=6)){
        return NULL;
    }

    if(PCI_BAR>0){ // 只实现了bar0
        return NULL;
    }

    memset(&args, 0, sizeof(args));
    ret = ioctl(pcie3x_fd[nDevIdx], GET_PCIE_BAR0_PHY_ADDR, (unsigned long)&args);
    if (ret < 0) {
        printf("Failed cmd GET_PCIE_DMA_PHY_ADDR\n");
        return NULL;
    }
    ptr = (PVOID)mmap(NULL,args.pcie_bar0_len,PROT_READ|PROT_WRITE,MAP_SHARED,pcie3x_fd[nDevIdx],CMD_GET_PCIE_BAR0);
    pcie_bar_len[nDevIdx][PCI_BAR] = args.pcie_bar0_len;
    printf("%s  %d map bar0 %p\n", __FUNCTION__, __LINE__, ptr);
    return ptr;
}

//sig回调函数
static void sigact_callback(int signal, siginfo_t *siginfo, void *context)
{
    // Silence the compiler
    (void)signal;
    (void)context;
    //siginfo_t *siginfo为驱动层上报给API的信息
}
//驱动通过sig信号通知应用，应用调用sigact_callback----通常使用在中断中
static int set_sig(int nDevIdx)
{
    int ret;
    struct sigaction sigact;
    struct ioctl_args args;

    memset(&args, 0, sizeof(args));
    memset(&sigact, 0, sizeof(sigact));

    sigact.sa_sigaction = sigact_callback;
    sigemptyset(&sigact.sa_mask);
    sigact.sa_flags = SA_RESTART | SA_SIGINFO;
    ret = sigaction(SIGRTMIN, &sigact, NULL);
    if (ret < 0) {
        printf("Failed to register sig\n");
        return WT_UNSUCCESS;
    }
    args.signal = SIGRTMIN;
    ret = ioctl(pcie3x_fd[nDevIdx], SET_SIGNAL, (unsigned long)&args);
    if (ret < 0) {
        printf("Failed to set signal\n");
        return WT_UNSUCCESS;
    }
    return ret;
}
static int del_sig(int nDevIdx)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));
    ret = ioctl(pcie3x_fd[nDevIdx], DEL_SIGNAL, (unsigned long)&args);
    if (ret < 0) {
        printf("Failed to del signal\n");
        return WT_UNSUCCESS;
    }
    return WT_SUCCESS;
}
//按nDevIdx打开设备，成功不返回句柄，返回设备编号----->此处是否修改
UINT Wtdriver_Open(UINT nDevIdx)
{
    char path[25];
    struct dev_id id;
     
    if(nDevIdx >= nMaxDevice){
        printf("assign DevId out of range\n");
        return WT_UNSUCCESS;
    }

    if(pcie3x_fd[nDevIdx] == 0){
        sprintf(path, "%s%d", CDEV_PATH, nDevIdx);

        if(access(path, F_OK) != 0){ // 设备不存在
            return WT_UNSUCCESS;
        }

        if(access(path, R_OK|W_OK) != 0){ // 设备没有访问权限
            printf("  access %s test failed\n", path);
            return WT_UNSUCCESS;
        }

        pcie3x_fd[nDevIdx] = open(path, O_RDWR|O_EXCL);
        if(pcie3x_fd[nDevIdx] < 0){
            pcie3x_fd[nDevIdx] = 0;
            printf("  open %s failed\n", path);
            return WT_UNSUCCESS;
        }

        WTdriver_Read_Devid(nDevIdx, &id);
        api_dev_id[nDevIdx].VendorID = id.VendorID;
        api_dev_id[nDevIdx].DeviceID = id.DeviceID;
        api_dev_id[nDevIdx].RevisionID = id.RevisionID;
        printf("  0x%x - 0x%x - 0x%x\n", api_dev_id[nDevIdx].VendorID, api_dev_id[nDevIdx].DeviceID, api_dev_id[nDevIdx].RevisionID);
        //挂接中断sig---通常用于中断或驱动层轮询函数通知应用层
        //set_sig(nDevIdx);
        for(UINT i=0;i<6;i++){
            pcie_bar_addr[nDevIdx][i] = Wtdriver_Memory_Map(nDevIdx,i);
        }
    }
    return WT_SUCCESS;
}

void Wtdriver_Close(UINT nDevIdx)
{
    if(nDevIdx >= nMaxDevice){
        printf("assign DevId out of range\n");
    }
    if(pcie3x_fd[nDevIdx]){
        //del_sig(nDevIdx);
        if(wt_dma_addr[nDevIdx]){
            munmap(wt_dma_addr[nDevIdx], wt_dma_len[nDevIdx]);
            wt_dma_addr[nDevIdx] = NULL;
            wt_dma_len[nDevIdx]= 0;
        }
        for (int i = 0; i < 6; i++){
            if(pcie_bar_addr[nDevIdx][i]){
               munmap(pcie_bar_addr[nDevIdx][i], pcie_bar_len[nDevIdx][i]);
                pcie_bar_addr[nDevIdx][i] = NULL; 
                pcie_bar_len[nDevIdx][i] = 0;
            }
        }

        close(pcie3x_fd[nDevIdx]);
        pcie3x_fd[nDevIdx] = 0;
    }
}

void Wtdriver_Read_PciConfig(UINT nDevIdx, PPCI_CONFIG_HEADER_0 pci_config) 
{     
    //函数暂不实现     
    int ret = 0;     
    struct ioctl_args args;      
    memset(&args, 0, sizeof(args));      
    if(nDevIdx >= nMaxDevice){         
        printf("assign DevId out of range\n");         
    }     
    if(pcie3x_fd[nDevIdx]){         
        ret = ioctl(pcie3x_fd[nDevIdx], 
        READ_ID, (unsigned long)&args);         
        if(!ret){             
            pci_config->VendorID = args.devid.VendorID;             
            pci_config->DeviceID = args.devid.DeviceID;             
            pci_config->RevisionID = args.devid.RevisionID;       
        }     
    } 
}

PVOID Wtdriver_GetMapAddress(UINT nDevIdx, UINT PCI_BAR)
{
    if((nDevIdx>nMaxDevice)||(pcie3x_fd[nDevIdx] == 0)||(PCI_BAR>0)){
        return NULL;
    }
    return pcie_bar_addr[nDevIdx][PCI_BAR];
}


LONGLONG Wtdriver_GetPhyAddress(UINT nDevIdx)
{
    //此处返回Wtdriver_Malloc_DMA_Length函数DMA分配后真实的物理地址
    int ret = 0;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    ret = ioctl(pcie3x_fd[nDevIdx], GET_PCIE_DMA_PHY_ADDR, (unsigned long)&args);
    if (ret < 0) {
        printf("Failed cmd GET_PCIE_DMA_PHY_ADDR\n");
        return WT_UNSUCCESS;
    }
    return ((LONGLONG)args.dma_phy_addr);
}
PVOID Wtdriver_DMA_Buffer_Map(UINT nDevIdx)
{
    int ret = 0;
    PVOID ptr = NULL;
    struct ioctl_args args;

    if((nDevIdx>nMaxDevice)||(pcie3x_fd[nDevIdx] == 0)){
        return NULL;
    }

    memset(&args, 0, sizeof(args));
    ret = ioctl(pcie3x_fd[nDevIdx], GET_PCIE_DMA_PHY_ADDR, (unsigned long)&args);
    if (ret < 0) {
        printf("Failed cmd GET_PCIE_DMA_PHY_ADDR\n");
        return NULL;
    }
    ptr = (PVOID)mmap(NULL,args.dma_len,PROT_READ|PROT_WRITE,MAP_SHARED,pcie3x_fd[nDevIdx],CMD_GET_DMA_MEMORY);
    wt_dma_len[nDevIdx] = args.dma_len;
    return ptr;
}

PVOID Wtdriver_GetDMAMemoryAddress(UINT nDevIdx)
{
    if((nDevIdx>nMaxDevice)||(pcie3x_fd[nDevIdx] == 0)){
        return NULL;
    }
    return wt_dma_addr[nDevIdx];
}

ULONG Wtdriver_Malloc_DMA_Length(UINT nDevIdx, ULONG uDMABUFLength, ULONG uBitWidth)
{
    //调用ioctl分配一段DMA内存，此内存与PCIE无关
    int ret = 0;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    args.dma_len = uDMABUFLength;
    args.dma_bitWidth = uBitWidth;
    printf("%s  %d  %lx  %lu\n", __FUNCTION__ , __LINE__ , args.dma_len, args.dma_bitWidth);
    ret = ioctl(pcie3x_fd[nDevIdx], SET_PCIE_DMA_PHY_ADDR, (unsigned long)&args);
    if (ret < 0) {
        printf("Failed cmd GET_PCIE_DMA_PHY_ADDR\n");
        return WT_UNSUCCESS;
    }
    printf("%s(%d):ret-%d,phy-0x%llx\n", __FUNCTION__ , __LINE__ , ret, args.dma_phy_addr);

    wt_dma_addr[nDevIdx] = Wtdriver_DMA_Buffer_Map(nDevIdx);
    if(wt_dma_addr[nDevIdx] == NULL){
        printf("Failed Wtdriver_DMA_Buffer_Map\n");
        return WT_UNSUCCESS;
    }
    printf("%s(%d):usr-0x%p\n", __FUNCTION__ , __LINE__ , wt_dma_addr[nDevIdx]);
    return WT_SUCCESS;
}

ULONG Wtdriver_Get_DMA_Data(UINT nDevIdx,void *buf, ULONG dma_off, ULONG cp_size)
{
    int ret = 0;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    args.dma_off = dma_off;
    args.cp_size = cp_size;
    args.user_addr = buf;

    ret = ioctl(pcie3x_fd[nDevIdx], COPY_DMA_USER, (unsigned long)&args);
    if (ret < 0) {
        printf("Failed cmd COPY_DMA_USER\n");
        return WT_UNSUCCESS;
    }

    return WT_SUCCESS;
}
