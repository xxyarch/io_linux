CC = g++
CFLAGS = -Wall -std=c++11 -fPIC  -g

#LDFLAGS = -shared -L ./Driver/output/pcie_api  -lpthread -lwtapi -fvisibility=hidden -fPIC
LDFLAGS = -shared -L .  -lpthread -lwtapi -fPIC -g

TARGET = librapidio.so

SRC := $(wildcard ./Source/SysMutex/*.cpp)
SRC += $(wildcard ./Source/Target/*.cpp)
SRC += $(wildcard ./Source/MicroDelay/*.cpp)
SRC += $(wildcard ./Source/SRIO/*.cpp)
SRC += $(wildcard ./Source/SpiFlash/*.cpp)
SRC += $(wildcard ./Source/UltraMem/*.cpp)
SRC += $(wildcard ./Source/XADC/*.cpp)
SRC += $(wildcard ./Source/XIIC/*.cpp)

OBJ := $(patsubst %.cpp, %.o, $(SRC))

#all: main
#    @echo "-------------------------------------------------"
#    @echo $(SRC)
#    @echo "-------------------------------------------------"
#    @echo $(OBJ)
#    @echo "-------------------------------------------------"

#	 gcc demo_linux/main.c -std=gnu99 -L . -lcfdx -lwtapi -lpthread -o main -g
#	 gcc demo_linux/integrated_test.c -std=gnu99 -L . -lcfdx -lwtapi -lpthread -o integrated_test -g
#	 g++ demo_linux/time_test.cpp -std=c++11 -L . -lcfdx -lwtapi -lpthread -o time_test -g
#	 g++ demo_linux/functest.cpp -std=c++11 -L . -lcfdx -lwtapi -lpthread -o functest -g
#	 g++ demo_linux/CfdxDebug.cpp -std=c++11 -L . -lcfdx -lwtapi -lpthread -o RegisterOption -g
#	 g++ demo_linux/FileCap.cpp -std=c++11 -L . -lcfdx -lwtapi -lpthread -o FileCap -g
#	 gcc demo_linux/dlp_loader.c -std=gnu99 -L . -lcfdx -lwtapi -lpthread -o loader -g
#	 g++ demo_linux/dlp_target.cpp -std=c++11 -L . -lcfdx -lwtapi -lpthread -o target -g
#	 gcc demo_linux/dlp_mesg.c -std=gnu99 -L . -lcfdx -lwtapi -lpthread -o mesg -g

#main:$(TARGET)

$(TARGET):$(OBJ)
	$(CC) $(OBJ) -o $(TARGET) $(LDFLAGS)

%.o:%.cpp
	$(CC) -c $^ -o $@ $(CFLAGS)

.PHONY:all clean
clean:
	rm -f $(OBJ) $(TARGET)
