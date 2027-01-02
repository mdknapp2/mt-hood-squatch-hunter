CC = cc65
CA = ca65
LD = ld65
PY = python3

ROM = mt_hood_squatch_hunter.nes
BUILD = build

CFLAGS = -Ors -Cl -t none --cpu 6502 -I src -I $(BUILD)

all: $(ROM)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/assets_done: tools/gen_assets.py | $(BUILD)
	$(PY) tools/gen_assets.py $(BUILD)
	touch $(BUILD)/assets_done

$(BUILD)/crt0.o: src/crt0.s $(BUILD)/assets_done
	$(CA) -t none --cpu 6502 -I $(BUILD) --bin-include-dir $(BUILD) src/crt0.s -o $@

$(BUILD)/audio.o: src/audio.s | $(BUILD)
	$(CA) -t none --cpu 6502 src/audio.s -o $@

$(BUILD)/zapper.o: src/zapper.s | $(BUILD)
	$(CA) -t none --cpu 6502 src/zapper.s -o $@

$(BUILD)/main.s: src/main.c src/nes.h $(BUILD)/assets_done
	$(CC) $(CFLAGS) src/main.c -o $@

$(BUILD)/main.o: $(BUILD)/main.s
	$(CA) -t none --cpu 6502 $(BUILD)/main.s -o $@

$(ROM): nes.cfg $(BUILD)/crt0.o $(BUILD)/audio.o $(BUILD)/zapper.o $(BUILD)/main.o
	$(LD) -C nes.cfg -m $(BUILD)/map.txt -o $@ $(BUILD)/crt0.o $(BUILD)/audio.o $(BUILD)/zapper.o $(BUILD)/main.o /usr/share/cc65/lib/none.lib
	@ls -lh $(ROM)

clean:
	rm -rf $(BUILD) $(ROM)

.PHONY: all clean
