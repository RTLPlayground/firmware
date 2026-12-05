CC = gcc
CCFLAGS = -Wall -o
ifndef BUILDDIR
	BUILDDIR = output
endif

.PHONY: all clean create_build_dir
all: $(BUILDDIR)/injector $(BUILDDIR)/fileadder \
	$(BUILDDIR)/crc_calculator $(BUILDDIR)/imagebuilder

create_build_dir:
	mkdir -p $(BUILDDIR)

clean:
	rm -rf $(BUILDDIR)

$(BUILDDIR)/injector: injector.c | create_build_dir
	gcc $^ $(CCFLAGS) $@

$(BUILDDIR)/fileadder: fileadder.c | create_build_dir
	gcc $^ $(CCFLAGS) $@ $(shell pkg-config --cflags --libs zlib)

$(BUILDDIR)/crc_calculator: crc_calculator.c | create_build_dir
	gcc $^ $(CCFLAGS) $@

$(BUILDDIR)/imagebuilder: imagebuilder.c | create_build_dir
	gcc $^ $(CCFLAGS) $@
