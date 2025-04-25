TARGETS:=$(shell find . -type f -name "*.c" -exec basename -s .c -a {} \;)

all: ${TARGETS}

%: %.c
	clang -emit-llvm -S -fno-discard-value-names -c -o $@.ll $< -g

	# CONTROL FLOW GRAPH PART 1

	# Generating cfg dot files ...
	opt -dot-cfg $@.ll

	# comment out above command and uncomment below command for clean version of flow charts
	# opt -dot-cfg-only $@.ll
	
	# Renaming all dot files to match <source_name>.<function_name>.cfg.dot ...
	@for f in .*.dot; do \
		if [ -f $$f ]; then \
			func=$$(echo $$f | sed 's/^\.//; s/\.dot$$//'); \
			mv $$f $@.$$func.cfg.dot; \
		fi; \
	done

	opt -load ../build/InstrumentPass.so -Instrument -S $@.ll -o $@.instrumented.ll
	opt -load ../build/CBIInstrumentPass.so -CBIInstrument -S $@.instrumented.ll -o $@.cbi.instrumented.ll
	opt -load ../build/ProfileInstrumentPass.so -ProfileInstrument -S $@.cbi.instrumented.ll -o $@.prof.instrumented.ll
	clang -o $@ -L${PWD}/../build -lruntime -lm $@.prof.instrumented.ll
	
fuzz-%: %
	@./test.sh $< 10s

clean:
	rm -rf *.ll *.cov *.jsonl *.json core.* fuzz_output_* ${TARGETS} *.dot .*.dot *.png
