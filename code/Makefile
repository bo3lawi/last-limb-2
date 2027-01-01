# Last Limb. Needs devkitPPC and libogc (devkitPro package "wii-dev").
ifeq ($(strip $(DEVKITPPC)),)
$(error Please set DEVKITPPC)
endif
include $(DEVKITPPC)/wii_rules

BUILD   := build
OGC     := $(DEVKITPRO)/libogc
INC     := -Isource -I$(BUILD) -Iwiiuse -Iwiiuse/ogc_internal -I$(OGC)/include
WINC    := $(INC) -I$(OGC)/include/bte -I$(OGC)/include/ogc -I$(OGC)/include/ogc/machine
FLAGS   := $(EXTRA) -O2 -g -ffast-math $(MACHDEP)
OBJ     := $(patsubst source/%.cpp,$(BUILD)/%.o,$(wildcard source/*.cpp)) \
           $(patsubst wiiuse/%.c,$(BUILD)/wu_%.o,$(wildcard wiiuse/*.c)) $(BUILD)/font_bin.o $(BUILD)/pak.o
# where the sounds and the levels of the story lie in MEM2: 26 MB up to its end (what IOS needs begins at 0x933e0000); pak.py refuses more
SND_AT  := 0x919e0000
ASSETS  := $(shell find assets/out -type f 2>/dev/null)

lastlimb.dol: $(BUILD)/lastlimb.elf data/sounds.pak tools/assets/dol_add.py
	elf2dol $< $(BUILD)/main.dol
	python3 tools/assets/dol_add.py $(BUILD)/main.dol data/sounds.pak $(SND_AT) $@
$(BUILD)/lastlimb.elf: $(OBJ) data/sounds.pak
	$(CXX) $(MACHDEP) -g $(OBJ) -Wl,--defsym=assets_snd=$(SND_AT) -Wl,--defsym=assets_snd_size=$$(stat -c %s data/sounds.pak) -Wl,--wrap=IOS_Write -L$(OGC)/lib/wii -lasnd -lfat -lbte -logc -lm -o $@
$(BUILD)/%.o: source/%.cpp $(wildcard source/*.h) $(BUILD)/font_bin.o
	$(CXX) $(FLAGS) -std=gnu++20 -Wall -fno-exceptions -fno-rtti $(INC) -c $< -o $@
$(BUILD)/wu_%.o: wiiuse/%.c wiiuse/ll_ext.h
	@mkdir -p $(BUILD)
	$(CC) $(FLAGS) -fno-strict-aliasing -DGEKKO $(WINC) -c $< -o $@
$(BUILD)/font_bin.o: data/font.bin
	@mkdir -p $(BUILD)
	bin2s -a 32 -H $(BUILD)/font_bin.h $< > $(BUILD)/font_bin.s
	$(CC) $(MACHDEP) -x assembler-with-cpp -c $(BUILD)/font_bin.s -o $@
# everything the asset scripts made, in one piece (tools/assets/pak.py)
data/assets.pak: $(ASSETS) tools/assets/pak.py
	python3 tools/assets/pak.py assets/out $@ rest
data/sounds.pak: $(ASSETS) tools/assets/pak.py
	python3 tools/assets/pak.py assets/out $@ snd
$(BUILD)/pak.o: data/assets.pak
	@mkdir -p $(BUILD)
	printf '.section .rodata\n.balign 32\n.global assets_pak\nassets_pak:\n.incbin "data/assets.pak"\n.balign 32\n' > $(BUILD)/pak.s
	$(CC) $(MACHDEP) -x assembler-with-cpp -c $(BUILD)/pak.s -o $@
clean:
	rm -rf $(BUILD) lastlimb.dol data/assets.pak
.PHONY: clean
