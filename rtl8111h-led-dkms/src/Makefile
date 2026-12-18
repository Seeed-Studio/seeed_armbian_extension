KSRC ?= /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

obj-m += rtl8111h-led.o

all:
	$(MAKE) -C $(KSRC) M=$(PWD) modules

clean:
	$(MAKE) -C $(KSRC) M=$(PWD) clean
