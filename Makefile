# PS3 TYPING MASTER - native PSL1GHT build
ifneq ($(strip $(PSL1GHT)),)
else ifneq ($(strip $(PS3DEV)),)
export PSL1GHT := $(PS3DEV)
else
$(error "Set PSL1GHT (and PS3DEV) to your ps3dev installation")
endif

TARGET := PS3-TYPING-MASTER
TITLE := PS3 TYPING MASTER
APPID := TYPING01
CONTENTID := UP0001-$(APPID)_00-0000000000000000
ICON0 := data/ICON0.PNG
SFOXML := data/sfo.xml
BUILDDIR := build

# Fontes-fonte ficam em data/fonts; package_files é a raiz do conteúdo do PKG.
PKGFILES := package_files

OFILES := source/main.o source/fb.o source/font.o source/ui_image.o
CFLAGS = -O2 -g -Wall -Wextra -std=gnu99 -mcpu=cell $(MACHDEP) $(LIBPSL1GHT_INC) -I$(PORTLIBS)/include -I$(PORTLIBS)/include/freetype2
LDFLAGS = $(MACHDEP) $(LIBPSL1GHT_LIB) -L$(PORTLIBS)/lib -Wl,-Map,$(TARGET).map
LIBS := -lfreetype -lpng -lz -lgcm_sys -lrsx -lsysutil -lio -lrt -llv2 -lm

include $(PSL1GHT)/ppu_rules
export LD := $(CC)

.PHONY: all pkg dist clean
all: pkg
pkg: $(TARGET).pkg

dist: pkg
	@mkdir -p dist
	@cp -f $(TARGET).gnpdrm.pkg dist/PS3-TYPING-MASTER.pkg
	@cp -f $(TARGET).pkg dist/PS3-TYPING-MASTER-debug.pkg
	@cd dist && sha256sum *.pkg > SHA256SUMS.txt
	@ls -l dist

clean:
	@rm -rf $(BUILDDIR) dist $(TARGET).elf $(TARGET).self $(TARGET).fake.self \
	        $(TARGET).pkg $(TARGET).gnpdrm.pkg $(TARGET).map source/*.o source/*.d
