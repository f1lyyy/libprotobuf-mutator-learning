CXX = clang++-14

LPM_DIR = /home/flyyy/workspace/fuzz/libprotobuf/libprotobuf-mutator
LPM_BUILD_DIR = $(LPM_DIR)/build

PROTOBUF_DIR = $(LPM_BUILD_DIR)/external.protobuf
PROTOBUF_LIB = $(PROTOBUF_DIR)/lib/libprotobufd.a
PROTOC = $(PROTOBUF_DIR)/bin/protoc

# 所有 absl 依赖库
ABSL_LIBS = $(wildcard $(PROTOBUF_DIR)/lib/libabsl*.a)

# utf8_range 库（protobuf 需要）
UTF8_RANGE_LIB = $(wildcard $(PROTOBUF_DIR)/lib/libutf8*.a)

INC_FLAGS = -I$(PROTOBUF_DIR)/include

PB_SRC_DIR = ./tmp_dir
PB_SRC = $(PB_SRC_DIR)/test.pb.cc

all: proto test

proto: test.proto
	mkdir -p $(PB_SRC_DIR)
	$(PROTOC) $< --cpp_out=$(PB_SRC_DIR)

test: test.cc $(PB_SRC)
	$(CXX) $(INC_FLAGS) -I$(PB_SRC_DIR) -o $@ $^ \
		-Wl,--start-group $(PROTOBUF_LIB) $(ABSL_LIBS) $(UTF8_RANGE_LIB) -Wl,--end-group \
		-pthread -ldl

clean:
	rm -rf $(PB_SRC_DIR) test

debug:
	@echo "PROTOBUF_LIB: $(PROTOBUF_LIB)"
	@echo "INC_FLAGS: $(INC_FLAGS)"
	@echo "PB_SRC_DIR: $(PB_SRC_DIR)"
	@echo "PB_SRC: $(PB_SRC)"


.PHONY: proto test clean