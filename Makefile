BUILD := build
FQBN  := arduino:avr:uno
PORT  := /dev/cu.usbmodem21101

$(BUILD):
	mkdir -p $(BUILD)

db: $(BUILD)
	@arduino-cli compile \
	  --fqbn $(FQBN) \
	  --build-path $(BUILD) \
	  --only-compilation-database \
	  .

compile: $(BUILD)
	@arduino-cli compile \
	  --fqbn $(FQBN) \
	  --build-path $(BUILD) \
	  .

upload: $(BUILD)
	@arduino-cli upload \
	  --port $(PORT) \
	  --fqbn $(FQBN) \
	  --build-path $(BUILD) \
	  .

try: compile upload
