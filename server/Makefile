# Tenký obal nad CMake, aby stačilo `make`, `make test`, `make clean`.
BUILD_DIR ?= build
BUILD_TYPE ?= Debug

.PHONY: all test clean release asan

all: $(BUILD_DIR)/Makefile
	$(MAKE) -C $(BUILD_DIR)

$(BUILD_DIR)/Makefile: CMakeLists.txt
	cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE)

release:
	$(MAKE) BUILD_DIR=build-release BUILD_TYPE=Release

# Build s AddressSanitizer a UBSan do build-asan/ (hlídá paměť a úniky místo valgrindu)
asan:
	cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug \
		-DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
	$(MAKE) -C build-asan

test: all
	cd $(BUILD_DIR) && ctest --output-on-failure

clean:
	rm -rf build build-release build-asan
