# LumiSDK workspace entrypoints

SUBDIR := liblumiapp

.PHONY: all shared static test clean install uninstall

all:
	$(MAKE) -C $(SUBDIR) all

shared:
	$(MAKE) -C $(SUBDIR) shared

static:
	$(MAKE) -C $(SUBDIR) static

test:
	$(MAKE) -C $(SUBDIR) test

clean:
	$(MAKE) -C $(SUBDIR) clean

install:
	$(MAKE) -C $(SUBDIR) install

uninstall:
	$(MAKE) -C $(SUBDIR) uninstall
