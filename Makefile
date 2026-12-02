CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Werror -O2
CPPFLAGS += -I.
BUILD    := build

ARDUINO_CLI ?= /opt/arduino-ide/resources/app/lib/backend/resources/arduino-cli
FQBN        ?= arduino:zephyr:unoq

SKETCH_SRC := CoolingModel.cpp Report.cpp
MODEL_SRC  := $(SKETCH_SRC) D8_Grinder_Cooling.ino

.PHONY: all test sim compile clean

all: test

# Unit tests + sketch-output test
test: $(BUILD)/test_cooling_model $(BUILD)/test_sketch
	@echo "--- model unit tests ---"
	@./$(BUILD)/test_cooling_model
	@echo "--- sketch run (stubbed Serial) ---"
	@./$(BUILD)/test_sketch

# Prints what the Serial Monitor would show
sim: $(BUILD)/simulate
	@./$(BUILD)/simulate

# Real compiler check against the installed Arduino UNO Q core
compile:
	$(ARDUINO_CLI) compile --fqbn $(FQBN) --build-path $(BUILD)/unoq .

$(BUILD)/test_cooling_model: test/test_cooling_model.cpp $(SKETCH_SRC) CoolingModel.h Report.h TestCases.h | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -o $@ test/test_cooling_model.cpp $(SKETCH_SRC)

$(BUILD)/simulate: test/simulate.cpp $(SKETCH_SRC) CoolingModel.h Report.h TestCases.h | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -o $@ test/simulate.cpp $(SKETCH_SRC)

$(BUILD)/test_sketch: test/test_sketch.cpp test/ArduinoStub.h $(MODEL_SRC) | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -x c++ -o $@ test/test_sketch.cpp $(SKETCH_SRC)

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
