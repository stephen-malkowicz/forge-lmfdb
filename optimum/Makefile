CC ?= cc
CFLAGS ?= -O3
# Set OPENMP= for a serial search without the OpenMP runtime.
OPENMP ?= -fopenmp
WARN = -std=gnu17 -Wall -Wextra -Werror
INCLUDES = -I../fast -I../reuse -I../lanes/crossing
BUILD = $(CC) $(CPPFLAGS) $(INCLUDES) $(WARN) $(CFLAGS)
OBJ = batch.o wide.o schedule.o prefix.o
PROGRAMS = terminal fg-run wide
TESTS = schedule_check slack_check batch_check wide_bench
GATES = ../reuse/gates.h ../fast/stage.h
TERM = $(wildcard *.h) ../reuse/rows_check.c ../reuse/row_dag.h $(GATES)

.PHONY: all test fuzz deep bench clean
all: liboptimum.a $(PROGRAMS)

liboptimum.a: $(OBJ)
	$(AR) rcs $@ $^
batch.o: batch.c batch.h mixed.h $(GATES)
	$(BUILD) -c $< -o $@
wide.o: wide.c wide.h ../reuse/prefix.h
	$(BUILD) -c $< -o $@
schedule.o: schedule.c schedule.h
	$(BUILD) -c $< -o $@
prefix.o: ../reuse/prefix.c ../reuse/prefix.h
	$(BUILD) -c $< -o $@
gates.o: ../reuse/gates.c $(GATES)
	$(BUILD) -c $< -o $@

terminal: terminal.c $(TERM) gates.o liboptimum.a
	$(BUILD) $(OPENMP) $< gates.o liboptimum.a $(LDFLAGS) -lgmp -o $@
fg-run: run.c batch.h $(GATES) liboptimum.a
	$(BUILD) $< liboptimum.a $(LDFLAGS) -o $@
wide: wide_main.c wide.h ../reuse/prefix_main.c ../reuse/prefix.h ../lanes/crossing/price.h liboptimum.a
	$(BUILD) -Wno-unused-function $< liboptimum.a $(LDFLAGS) -o $@

schedule_check: schedule_check.c schedule.h liboptimum.a
	$(BUILD) $< liboptimum.a $(LDFLAGS) -o $@
slack_check: slack_check.c
	$(BUILD) -UNDEBUG $< $(LDFLAGS) -o $@
batch_check: batch_check.c batch.h $(GATES) gates.o liboptimum.a
	$(BUILD) $< gates.o liboptimum.a $(LDFLAGS) -o $@
wide_bench: wide_bench.c wide.h ../reuse/prefix.h liboptimum.a
	$(BUILD) $< liboptimum.a $(LDFLAGS) -o $@

deep: export DEEP=1
deep test fuzz: all schedule_check slack_check
	CC="$(CC)" OPENMP="$(OPENMP)" sh check_terminal.sh
	CC="$(CC)" sh check_batch.sh
	CC="$(CC)" sh check_wide.sh

# Keep stdout machine-readable with make -s bench. Temporary columns
# never overwrite the stored measurements.
bench: all batch_check wide_bench
	@set -eu; d=$$(mktemp -d); trap 'rm -rf "$$d"' EXIT; \
	./terminal emit 16 >"$$d/radix.fg" 2>"$$d/report"; cat "$$d/report"; \
	./terminal quick; ./terminal split; ./terminal defer; ./terminal joint 6; \
	./batch_check "$$d/radix.fg" joint.fg terminal; ./wide_bench

clean:
	$(RM) $(OBJ) gates.o liboptimum.a $(PROGRAMS) $(TESTS)
