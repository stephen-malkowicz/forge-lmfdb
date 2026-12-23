CC ?= cc
JSON_LIBS ?= -ljson-c
CFLAGS ?= -O3 -march=native
WARN = -std=gnu17 -Wall -Wextra -Wpedantic -fopenmp-simd
LD = $(LDFLAGS) $(JSON_LIBS) -lcrypto -lm
SRC = ../src
S = $(SRC)/main.c $(SRC)/map.c $(SRC)/scan.c $(SRC)/probe.c $(SRC)/pack.c
H = $(SRC)/internal.h $(SRC)/lf.h $(SRC)/meter.h
CMD = $(CC) $(CFLAGS) $(CPPFLAGS) $(WARN)
.PHONY: all clean checks profile
all: watch forge.trace forge.fast forge.stream scale audit stage_check core_check align_fast cover_fast libforgerange.a
watch: watch.c
	$(CMD) $< -o $@
forge.trace: $(S) $(H)
	$(CMD) -DLF_METER $(S) -o $@ $(LD)
forge.fast: $(S) $(H)
	$(CMD) $(S) -o $@ $(LD)
forge.stream: $(S) $(H)
	$(CMD) -DLF_PREFIX=0 $(S) -o $@ $(LD)
scale: ../tests/scale.c $(SRC)/map.c $(SRC)/scan.c $(H)
	$(CMD) $(filter %.c,$^) -o $@ -Wl,--wrap=mmap,--wrap=munmap -lcrypto
audit: $(SRC)/audit.c $(SRC)/map.c $(H)
	$(CMD) $(filter %.c,$^) -o $@ -lgmp $(LD)
stage_check: stage.c stage_check.c stage.h
	$(CMD) stage.c stage_check.c -o $@ -lgmp
core_check: core_check.c
	$(CMD) $< -o $@ -lgmp
align_fast: align_fast.c ../lanes/alignment/state.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=gnu11 -Wall -Wextra -I../lanes/alignment $< -o $@
cover_fast: cover_fast.c ../lanes/crossing/price.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=gnu11 -Wall -Wextra -I../lanes/crossing $< -o $@
ring_fast: ring_fast.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=gnu11 -fopenmp -Wall -Wextra $< -o $@
lf_range.o: lf_range.c lf_range.h $(SRC)/lf.h
	$(CMD) -I$(SRC) -c -o $@ $<
libforgerange.a: lf_range.o
	$(AR) rcs $@ $^
checks: all
	sh check_pack.sh
	./core_check
	./stage_check
	bash check_range.sh
	sh check_coverage.sh
	bash check_align.sh
profile: all
	@sh profile.sh
clean:
	rm -f watch forge.trace forge.fast forge.stream scale audit stage_check core_check align_fast cover_fast ring_fast libforgerange.a lf_range.o
