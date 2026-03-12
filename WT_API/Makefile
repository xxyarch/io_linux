#CC=gcc
#CFLAGS=-Wall -fPIC -shared

#all: libwtapi.so
#libwtapi.so: wtapi_pci.o	$(CC）-Wall $(CFLAGS) -o $@ $^

#%.o: %.c  	#####$(CC) $(CFLAGS) -c -o $@ $<

#clean:	#rm -f *.o libwtapi.so
##ARCH:=arm64 
##CROSS_COMPILE=aarch64-buildroot-linux-gnu-
PWD_M := $(shell pwd)
API_D := output/pcie_api

obj_u := demo

LIB_SOURCE := wtapi_pci.c
LIB := wtapi

all:$(obj_u)

$(obj_u):
	gcc -Wall -std=gnu99 -I ./ ${LIB_SOURCE} -o lib${LIB}.so -shared -fPIC -g
	gcc -Wall -std=gnu99 -O0 -g ${LIB_SOURCE} $(obj_u).c -o ${obj_u} -pthread -g
	mkdir ${API_D} -p && cp libwtapi.so wtapi_pci.h  ${API_D} -f

clean:
	rm -f ${obj_u} *.o *.so
	rm output -rf

  

