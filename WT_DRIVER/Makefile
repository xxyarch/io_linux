#
# Makefile for the linux arm zynq pl-ps irq driver
#

# KERNELDIR=/home/loouos/Documents/share/OK3588_Linux_fs/kernel
# KERNELDIR=/home/loodeb/Documents/Kernel/linux-5.4.77
# KERNELDIR=/home/loodeb/Documents/Kernel/a

KERNELDIR=/lib/modules/$(shell uname -r)/build

PWD :=$(shell pwd)
obj-m := pcie3x_dri.o

default:
	$(MAKE) -C  $(KERNELDIR) M=$(PWD)  modules 
clean:
	rm -rf *.o *.ko *.mod.o *.mod.c *.symvers *.order


