# From the repository root, with PS2DEV, PS2SDK and ROM_PATH set.
BUILD := build/ps2
CXX := mips64r5900el-ps2-elf-g++
SDK := $(PS2SDK)
PORTS := $(SDK)/ports
GSKIT := $(PS2DEV)/gsKit
CXXFLAGS := -G0 -O2 -D_EE -D__PS2__ -DAID_PS2 -I$(SDK)/ee/include -I$(SDK)/common/include -I$(PORTS)/include -I$(GSKIT)/include -Isrc -I$(BUILD) -fno-math-errno -fomit-frame-pointer
SDL_CFLAGS := -I$(PORTS)/include/SDL2
include Makefile
.DEFAULT_GOAL := ps2
$(BUILD)/src/Play.o: $(BUILD)/fonts.hpp
$(BUILD)/fonts.hpp: ps2/fonts.py assets/Atkinson.ttf assets/PressStart2P.ttf
	@mkdir -p $(@D)
	python3 $< > $@.tmp
	mv $@.tmp $@
ELF := $(BUILD)/DELUXE.ELF
.PHONY: ps2
ps2: $(ELF)
$(ELF): $(CORE) $(GUI) $(BUILD)/src/Play.o
	$(CXX) -G0 -T$(SDK)/ee/startup/linkfile $(LDFLAGS) -Wl,--defsym=_stack_size=524288,-zmax-page-size=128,-Map,$(BUILD)/deluxe.map -o $@ $^ -L$(SDK)/ee/lib -L$(PORTS)/lib -L$(GSKIT)/lib -Wl,--start-group -lSDL2main -lSDL2 -lps2_drivers -lpatches -lgskit -ldmakit -laudsrv -lpad -lmtap -lfileXio -lmc -lpoweroff -ldebug -lm -lc -lkernel -lcglue -lcdvd -lpthread -lpthreadglue -Wl,--end-group
	mips64r5900el-ps2-elf-strip --strip-unneeded $@
	mips64r5900el-ps2-elf-size $@

-include $(wildcard $(BUILD)/third_party/imgui/*.d $(BUILD)/third_party/imgui/backends/*.d)
