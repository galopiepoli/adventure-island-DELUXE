# Linux + SDL2. Invoke from the project root with ROM_PATH set.
BUILD := build/pad
CXXFLAGS := -O2 -DAID_PS2 -Ibuild/ps2
include Makefile
.DEFAULT_GOAL := pad-tests
.PHONY: pad-tests
pad-tests: $(BUILD)/pad-test check-sdl check-coop check-deluxe
	SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy python3 ps2/run-pad-test.py "$(BUILD)/pad-test" "$(ROM_PATH)"
build/ps2/fonts.hpp: ps2/fonts.py assets/Atkinson.ttf assets/PressStart2P.ttf
	@mkdir -p $(@D)
	python3 $< > $@
$(BUILD)/src/Play.o $(BUILD)/ps2/PadTest.o: build/ps2/fonts.hpp
$(BUILD)/ps2/PadTest.o: generated/Island.cpp
$(BUILD)/ps2/PadTest.o: CPPFLAGS += -Ithird_party/imgui -Ithird_party/imgui/backends $(SDL_CFLAGS)
$(BUILD)/pad-test: $(CORE) $(GUI) $(BUILD)/ps2/PadTest.o
	$(CXX) $(LDFLAGS) -o $@ $^ $(SDL_LIBS)
