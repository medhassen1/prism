BUILD ?= build

.PHONY: all test clean render gallery sanitize tsan preview

all:
	cmake -S . -B $(BUILD) -DCMAKE_BUILD_TYPE=Release
	cmake --build $(BUILD) -j

test: all
	$(BUILD)/prism_tests

render: all
	$(BUILD)/prism scenes/spheres.scene -o $(BUILD)/spheres.ppm -w 400 -s 50

gallery: all
	scripts/render_all.sh build/gallery -s 30

preview: all
	$(BUILD)/prism scenes/spheres.scene -o $(BUILD)/preview.ppm -w 160 -s 10 -q --ascii

sanitize:
	cmake -S . -B build-san -DCMAKE_BUILD_TYPE=Debug -DPRISM_SANITIZE=ON -DPRISM_WERROR=ON
	cmake --build build-san -j
	build-san/prism_tests

tsan:
	cmake -S . -B build-tsan -DCMAKE_BUILD_TYPE=Debug -DPRISM_TSAN=ON -DPRISM_WERROR=ON
	cmake --build build-tsan -j
	build-tsan/prism_tests

clean:
	rm -rf $(BUILD) build-san build-tsan
