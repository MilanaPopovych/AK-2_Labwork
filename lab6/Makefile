# normal makefile
ARCH ?= arm
CROSS_COMPILE ?= arm-linux-gnueabihf-

KDIR ?= /home/popovych-milana/repos/linux-stable

default:
	$(MAKE) -C $(KDIR) M=$$PWD ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules
	cp hello.ko hello.ko.unstripped
	$(CROSS_COMPILE)strip -g hello.ko

install: default
	echo "hello.ko" | cpio -o -H newc | gzip -9 > /tmp/mod.cpio.gz
	cat ~/repos/busybox/base_rootfs.cpio.gz /tmp/mod.cpio.gz > ~/repos/busybox/rootfs.cpio.gz

clean:
	$(MAKE) -C $(KDIR) M=$$PWD ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) clean
	rm -f hello.ko.unstripped

%.s %.i: %.c
	$(MAKE) -C $(KDIR) M=$$PWD ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) $@
