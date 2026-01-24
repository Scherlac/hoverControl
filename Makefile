# Makefile for ESP32 C3 Xbox UI project
# Requires Arduino CLI installed (run install.ps1 first)

# Board configuration
FQBN = esp32:esp32:esp32c3
SKETCH_DIR = .
BUILD_CACHE = .build_cache
JOBS = 4  # Number of parallel jobs for compilation

# Default target
all: compile

# Compile the sketch
compile:
	arduino-cli compile --fqbn $(FQBN) --build-cache-path $(BUILD_CACHE) --jobs $(JOBS) $(SKETCH_DIR)

# Upload to board (replace COM3 with your actual port)
upload:
	arduino-cli upload --fqbn $(FQBN) --port COM3 $(SKETCH_DIR)

# Compile and upload
deploy: compile upload

# Clean build cache
clean:
	arduino-cli cache clean

# Monitor serial output (replace COM3 with your actual port)
monitor:
	arduino-cli monitor --port COM3 --fqbn $(FQBN)

.PHONY: all compile upload deploy clean monitor