BUILD ?= build

.PHONY: all test clean render

all:
	cmake -S . -B $(BUILD) -DCMAKE_BUILD_TYPE=Release
	cmake --build $(BUILD) -j

test: all
	$(BUILD)/prism_tests

render: all
	$(BUILD)/prism scenes/spheres.scene -o $(BUILD)/spheres.ppm -w 400 -s 50

clean:
	rm -rf $(BUILD)
