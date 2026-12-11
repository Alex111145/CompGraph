MAKE = make
ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))

all: build_engine build_client

build_engine: 
	$(MAKE) -C $(ROOT)/engine all

build_client: build_engine
	$(MAKE) -C $(ROOT)/client all

clean: clean_engine clean_client

clean_engine: 
	$(MAKE) -C $(ROOT)/engine clean

clean_client: 
	$(MAKE) -C $(ROOT)/client clean

.PHONY: clean_engine clean_client

