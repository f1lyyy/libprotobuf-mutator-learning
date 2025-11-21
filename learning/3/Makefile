CXX       = clang++-14
TARGET    = lpm_libfuzz

PB_SRC_DIR = ../1/tmp_dir
PB_SRC     = $(PB_SRC_DIR)/test.pb.cc

CXXFLAGS = -g -fsanitize=fuzzer,address -pthread
CPPFLAGS = -I$(PB_SRC_DIR) -I$(PROTOBUF_DIR)/include

DLLVMENTRY_POINT = -DLLVMFuzzerTestOneInput=FuzzTEST

LPM_DIR         = $(HOME)/workspace/fuzz/libprotobuf/libprotobuf-mutator
PROTOBUF_DIR    = $(LPM_DIR)/build/external.protobuf
PROTOBUF_LIB    = $(PROTOBUF_DIR)/lib/libprotobufd.a
ABSL_LIBS       = $(wildcard $(PROTOBUF_DIR)/lib/libabsl*.a)
UTF8_RANGE_LIB  = $(wildcard $(PROTOBUF_DIR)/lib/libutf8*.a)
LPM_LIB         = $(LPM_DIR)/build/src/libfuzzer/libprotobuf-mutator-libfuzzer.a \
                  $(LPM_DIR)/build/src/libprotobuf-mutator.a
INC_FLAGS     	= -I$(PB_SRC_DIR) -I$(LPM_DIR)
				

all: $(TARGET)

harness.o: harness.cc
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(DLLVMENTRY_POINT) -c $< -o $@

$(TARGET): harness.o lpm_libfuzz.cc $(PB_SRC)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(INC_FLAGS) \
		-o $@ harness.o lpm_libfuzz.cc $(PB_SRC) \
		-Wl,--start-group $(LPM_LIB) $(PROTOBUF_LIB) $(ABSL_LIBS) $(UTF8_RANGE_LIB) -Wl,--end-group \
		-ldl

clean:
	rm -f $(TARGET) harness.o crash-*

.PHONY: all clean