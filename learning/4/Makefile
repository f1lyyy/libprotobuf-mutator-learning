CXX       = clang++-14
TARGET    = afl_lpm_mutator.so
FUZZ_TARGET = vuln

PB_SRC_DIR = ../1/tmp_dir
PB_SRC     = $(PB_SRC_DIR)/test.pb.cc

CXXFLAGS = -g -fPIC -pthread
CPPFLAGS = -I$(PB_SRC_DIR) -I$(PROTOBUF_DIR)/include


LPM_DIR         = $(HOME)/workspace/fuzz/libprotobuf/libprotobuf-mutator
PROTOBUF_DIR    = $(LPM_DIR)/build/external.protobuf
PROTOBUF_LIB    = $(PROTOBUF_DIR)/lib/libprotobufd.a
ABSL_LIBS       = $(wildcard $(PROTOBUF_DIR)/lib/libabsl*.a)
UTF8_RANGE_LIB  = $(wildcard $(PROTOBUF_DIR)/lib/libutf8*.a)
LPM_LIB         = $(LPM_DIR)/build/src/libprotobuf-mutator.a

AFLPP_DIR       = $(HOME)/workspace/fuzz/libprotobuf/learning/AFLplusplus
INC_FLAGS     	= -I$(PB_SRC_DIR) -I$(LPM_DIR) -I$(AFLPP_DIR)/include
				

all: $(TARGET) $(FUZZ_TARGET)


$(FUZZ_TARGET): $(FUZZ_TARGET).cc
	$(AFLPP_DIR)/afl-clang-fast++ -o $@ $^ -fsanitize=address -g

$(TARGET): afl_lpm_mutator.cc $(PB_SRC)
	$(CXX) -shared -Wall -O3 $(CXXFLAGS) $(CPPFLAGS) $(INC_FLAGS) \
		-o $@ $^ \
		-Wl,--start-group $(LPM_LIB) $(PROTOBUF_LIB) $(ABSL_LIBS) $(UTF8_RANGE_LIB) -Wl,--end-group \
		-ldl

fuzz:
	$(AFLPP_DIR)/afl-fuzz -i input_dir -o output_dir -- ./$(FUZZ_TARGET) @@


clean:
	rm -f $(TARGET) $(FUZZ_TARGET)

debug:
	@echo "AFLPP_DIR: $(AFLPP_DIR)"

.PHONY: all clean