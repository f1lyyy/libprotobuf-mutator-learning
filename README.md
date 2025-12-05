# libprotobuf-mutator-training

## 目录

- [基本信息](#基本信息)
- [依赖安装](#依赖安装)
- [编译流程](#编译流程)
- [使用方法](#使用方法)
  - [protobuf的简单使用](#protobuf的简单使用)
  - [libprotobuf和libfuzzer的简单联动 - 基本使用](#libprotobuf和libfuzzer的简单联动---基本使用)
  - [libprotobuf和libfuzzer的简单联动 - 构建变异约束](#libprotobuf和libfuzzer的简单联动---构建变异约束)
  - [AFL++使用自定义变异策略](#AFL使用自定义变异策略)
    - [AFL++环境准备](#AFL环境准备)
    - [部分源码分析](#部分源码分析)
    - [实践](#实践)

# 基本信息

repo: [https://github.com/google/libprotobuf-mutator](https://github.com/google/libprotobuf-mutator "https://github.com/google/libprotobuf-mutator")

# 依赖安装

```bash 
sudo apt-get update
sudo apt-get install protobuf-compiler libprotobuf-dev binutils cmake \
  ninja-build liblzma-dev libz-dev pkg-config autoconf libtool
```


# 编译流程

clone仓库

```bash 
git clone https://github.com/google/libprotobuf-mutator.git
mkdir build
cd build
<cmake .. xxxx>
```


下面是对于cmake指令的解释，假设这里需要使用本机的clang-14和clang++-14，那么指令如下

下方的-GNinja指定了构建系统的生成器，因为其效果比makefile好用，然后-DCMAKE\_C\_COMPILER和-DCMAKE\_CXX\_COMPILER分别指定了CC和CXX，最后的-DCMAKE\_BUILD\_TYPE是构建类型

```bash 
cmake .. -GNinja -DCMAKE_C_COMPILER=clang-14 -DCMAKE_CXX_COMPILER=clang++-14 -DCMAKE_BUILD_TYPE=Debug
```


同样的，也可以提前使用环境变量的形式

```bash 
export CC=clang-14
export CXX=clang++-14
cmake .. -GNinja -DCMAKE_BUILD_TYPE=Debug
```


对于这个选项也可以开启`LIB_PROTO_MUTATOR_DOWNLOAD_PROTOBUF=ON`，作用是会下载合适的protobuf的二进制文件，这样后续编译proto文件的时候，就可以使用这个随编译时下载的protoc了

> 使用任意选项时前面需要加上-D，对应上面的来说就是`-DLIB_PROTO_MUTATOR_DOWNLOAD_PROTOBUF=ON`

另外一种方式是直接apt 安装`sudo apt install -y protobuf-compiler`

接着执行如下指令，可以开始编译。指令的区别在于ninja直接编译不进行测试检查，ninja check会有一个编译后的检查，时间会比直接执行ninja长一点

```text 
ninja
ninja check
```


如果想要安装到`/usr/local/include/`下，执行`sudo ninja install` ，最后会出现在`/usr/local/include/libprotobuf-mutator`

# 使用方法

全部的代码见github：xxxxx

> 等待施工

## protobuf的简单使用

如果上方编译的参数开启了`-DLIB_PROTO_MUTATOR_DOWNLOAD_PROTOBUF=ON` ，那么在/yourpath/libprotobuf-mutator/build/external.protobuf/bin/目录下存在

```bash 
➜  bin git:(master) ls -al      
total 85172
drwxrwxr-x 2 flyyy flyyy     4096 Nov 12 15:26 .
drwxrwxr-x 7 flyyy flyyy     4096 Nov 12 15:26 ..
lrwxrwxrwx 1 flyyy flyyy       13 Nov 12 15:26 protoc -> protoc-29.3.0
-rwxr-xr-x 1 flyyy flyyy 87202720 Nov 12 15:26 protoc-29.3.0
```


这里的protoc使用来编译.proto文件的，例如将test.proto文件编译之后，会得到test.pb.cc和test.pb.h，其中涉及到protobuf实现的一些细节

接着来写一个简单的protobuf实例

先完成test.proto部分，我这里采用proto3的语法

```protocol buffers 
syntax = "proto3";

message TEST {
  uint32 a = 1;
  string b = 2;
}
```


接着是test.cc的部分

```c++ 
#include "test.pb.h"
#include <iostream>

int main() {
    TEST test;
    std::cout << test.a() << std::endl;  // 输出: 0
    std::cout << test.b() << std::endl;  // 输出: (空字符串)
    
    // 设置值
    test.set_a(42);
    test.set_b("hello");
    std::cout << test.a() << std::endl;  // 输出: 42
    std::cout << test.b() << std::endl;  // 输出: hello

    return 0;
}
```


最后设置makefile，下方我指定了本地的clang++-14，然后设置了一些头文件和静态库的位置，其中debug部分可以帮助我输出一些目录是否正确。

```makefile 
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
```


上方写头文件的索引的时候，指定对应的目录，编译器会搜索对应的头文件，因此不需要写成完全的相对路径或者绝对路径，所以我的test.cc文件中的头文件是用了`"test.pb.h"` ，路径匹配的事情交给编译器

proto的设计逻辑是，我在当前编译的目录下创建了tmp\_dir，然后将protoc编译生成的文件输出到这个文件夹下

> \$< 指的是依赖第一项
> \$@ 指的是目标名称，也就是 : 前面的部分
> \$^指的是所有的依赖，但是去掉重叠的项目

test的需要提一嘴，之前可能只需要指定一两个静态库，同时注意顺序就行，但是由于protobuf的更新，各个静态库之间的调用也越来越复杂，所以各个库之间的调用关系越来越复杂，存在循环调用，所以我采用了-Wl,--start-group --end-group的结构，只需要指定需要的静态库，然后这里会自动处理他们的调用关系，可以看下图就是很好的说明，这几个库之间的循环调用很复杂。下面的-pthread是正常选项，最后的-ldl是为了可以使用动态链接库。

![](https://cdn.jsdelivr.net/gh/f1lyyy/blog_photo@main/libprotobuf-mutator-training/image_-j5-IW-N91.png)

正常的test执行会有如下输出

```bash 
➜  1 ./test                                                                                                                                                                 
0

42
hello
➜  1 

```


## libprotobuf和libfuzzer的简单联动 - 基本使用

先设置harness.cc，这是需要fuzz的目标函数，逻辑很简单，当libfuzzer变异生成的data\[0]=='\x01'时，触发crash

```c++ 
#include <stdint.h>
#include <stddef.h>

extern "C" int FuzzTEST(const uint8_t *data, size_t size) {
    if(data[0] == '\x01') {
        __builtin_trap();
    }
    return 0;
}
```


lpm\_libfuzz.cc

下面的头文件只写了部分路径，剩下的就交给编译器寻找。

这个函数ProtobufTodata从函数签名就可以看出来，使用来变异data的，需要留意的是其中有一个环境变量的获取getenv("LPM\_DUMP\_PATH")，这里如果开启，则可以将当前的message保存到本地路径下，这个也许可以成为保存种子的方法？

需要注意到FuzzTEST的函数签名，第一个参数类型是const uint8\_t \*data，所以我这里调用reinterpret\_cast将LPM\_DATA的类型转化成const uint8\_t \*data

> 使用这个const auto&是为了避免拷贝，直接引用了message的a字段

```c++ 
#include <cstdint>
#include <string>
#include <fstream>
#include "test.pb.h"
// #include "../../libprotobuf-mutator/src/libfuzzer/libfuzzer_macro.h"
#include "src/libfuzzer/libfuzzer_macro.h"

extern "C" int FuzzTEST(const uint8_t *data, size_t size);

std::string ProtobufTodata(TEST message){
    std::stringstream ss;
    const auto& field_1 = message.a();
    const auto& field_2 = message.b();

    ss.write(reinterpret_cast<const char*>(&field_1), sizeof(field_1));

    if (field_2.size() > 0) {
        ss.write(field_2.c_str(), field_2.size());
    }

    std::string res = ss.str();

    if (const char *dump_path = getenv("LPM_DUMP_PATH")) {
        std::ofstream dump_file(dump_path, std::ios::binary);
        dump_file.write(res.data(), res.size());
        dump_file.close();
    }

    return res;
}

DEFINE_PROTO_FUZZER(const TEST& message) {
    std::string LPM_DATA = ProtobufTodata(message);

    FuzzTEST(
        reinterpret_cast<const uint8_t*>(LPM_DATA.data()),
        LPM_DATA.size()
    );

}
```


下面是Makefile

```makefile 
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
INC_FLAGS       = -I$(PB_SRC_DIR) -I$(LPM_DIR)
        

all: $(TARGET)

harness.o: harness.cc
  $(CXX) $(CXXFLAGS) $(CPPFLAGS) $(DLLVMENTRY_POINT) -c $< -o $@

$(TARGET): harness.o lpm_libfuzz.cc $(PB_SRC)
  $(CXX) $(CXXFLAGS) $(CPPFLAGS) $(INC_FLAGS) \
    -o $@ harness.o lpm_libfuzz.cc $(PB_SRC) \
    -Wl,--start-group $(LPM_LIB) $(PROTOBUF_LIB) $(ABSL_LIBS) $(UTF8_RANGE_LIB) -Wl,--end-group \
    -ldl

clean:
  rm -f $(TARGET) harness.o

.PHONY: all clean
```


注意下这里DLLVMENTRY\_POINT = -DLLVMFuzzerTestOneInput=FuzzTEST。在编译时，预处理器会把所有的 LLVMFuzzerTestOneInput 文本替换为 FuzzTEST，而对于libfuzzer来说，入口函数为LLVMFuzzerTestOneInput，通过这样替换之后，入口函数就变成了FuzzTEST

剩下的头文件目录和静态链接库只需要注意别出错就行，我本地路径为这样，所以当我使用test.pb.cc的是欧路径的目录指定为"../1/tmp\_dir"

```makefile 
./
├── 1
│   ├── Makefile
│   ├── test
│   ├── test.cc
│   ├── test.proto
│   └── tmp_dir
│       ├── test.pb.cc
│       └── test.pb.h
├── 2
│   ├── .gdb_history
│   ├── Makefile
│   ├── crash-4af3563f67a8aebbb6f834218490962bfd3a8d11
│   ├── harness.cc
│   ├── harness.o
│   ├── lpm_libfuzz
│   └── lpm_libfuzz.cc
└── 3
    ├── Makefile
    ├── crash-2dd189e901dd69a0a530c561d32f1274f7406bf1
    ├── harness.cc
    ├── harness.o
    ├── lpm_libfuzz
    └── lpm_libfuzz.cc
```


接着就执行编译好的libfuzzer，下面是crash的信息，crash的样本也进行了保存

![](https://cdn.jsdelivr.net/gh/f1lyyy/blog_photo@main/libprotobuf-mutator-training/image_QTJUl18Mfa.png)

样本内容如下

```bash 
➜  2 cat crash-02e994795a1fa8eecbbd7cdeb3ac807de16941b1 
a: 1
b: "]pbpb\000\000\000\000\000\000\000\000\000\000\000\000\002\000@\0000\\000\000\000"
➜  2 
```


接着可以使用gdb调试，这里需要注意的是不能开启asan，所以需要设置环境变量ASAN\_OPTIONS=detect\_leaks=0，也可以直接执行ASAN\_OPTIONS=detect\_leaks=0 gdb ./lpm\_libfuzz，接着再run crash-02e994795a1fa8eecbbd7cdeb3ac807de16941b1，看栈回溯就行

![](https://cdn.jsdelivr.net/gh/f1lyyy/blog_photo@main/libprotobuf-mutator-training/image_BssCJthjBg.png)

需要注意的一个于**序列化相关的问题**，待补充

## libprotobuf和libfuzzer的简单联动 - 构建变异约束

这里和上方的基本使用代码基本完全一致，只有发送了变化lpm\_libfuzz.cc

```c++ 
#include <cstdint>
#include <string>
#include <fstream>
#include "test.pb.h"
// #include "../../libprotobuf-mutator/src/libfuzzer/libfuzzer_macro.h"
#include "src/libfuzzer/libfuzzer_macro.h"

bool is_custom_mutation = false;

extern "C" int FuzzTEST(const uint8_t *data, size_t size);

std::string ProtobufTodata(TEST message){
    std::stringstream ss;
    const auto& field_1 = message.a();
    const auto& field_2 = message.b();

    ss.write(reinterpret_cast<const char*>(&field_1), sizeof(field_1));

    if (field_2.size() > 0) {
        ss.write(field_2.c_str(), field_2.size());
    }

    std::string res = ss.str();

    if (const char *dump_path = getenv("LPM_DUMP_PATH")) {
        std::ofstream dump_file(dump_path, std::ios::binary);
        dump_file.write(res.data(), res.size());
        dump_file.close();
    }

    return res;
}

DEFINE_PROTO_FUZZER(const TEST& message) {
    
    if (!is_custom_mutation) {
        protobuf_mutator::libfuzzer::RegisterPostProcessor(
            TEST::descriptor(),
            [](google::protobuf::Message* message, unsigned int seed) {
                TEST *tmp = reinterpret_cast<TEST*>(message);
                if (seed % 2 == 0) {
                    tmp->set_b("flyyy");
                } else {
                    tmp->set_b("yyylf");
                }
            }
        );

        is_custom_mutation = true;
        return;
    }
    

    std::string LPM_DATA = ProtobufTodata(message);

    FuzzTEST(
        reinterpret_cast<const uint8_t*>(LPM_DATA.data()),
        LPM_DATA.size()
    );

}
```


主要添加了一个注册的函数，类似于AFL里的posthandler函数。在libfuzz里是protobuf\_mutator::libfuzzer::RegisterPostProcessor()函数，第一个参数是TEST::descriptor()，第二个参数是一个lambda函数，这个函数的第一个参数是protobuf的原始类型，第二个参数是seed

进入流程之后，首先将message的类型转换一下，接着是约束的逻辑，要么是"flyyy"，要么是"yyylf"。然后设置标志位，这个注册函数只执行一次

容易产生疑问的是这个RegisterPostProcessor的作用是否可以被如下的代码片段替代

```c++ 
DEFINE_PROTO_FUZZER(const TEST &test_proto) {
    // 方案 A: 直接修改？
    if (test_proto.b() != "FUCK" && test_proto.b() != "SHIT") {
        test_proto.set_b("FUCK");  // ❌ 编译错误! test_proto 是 const
    }
    
    // 方案 B: 创建副本？
    TEST modified = test_proto;
    if (modified.b() != "FUCK" && modified.b() != "SHIT") {
        modified.set_b("FUCK");
    }
    auto s = ProtoToData(modified);
    FuzzTEST(...);
}
```


答案是不可以，因为如果已经可以执行到上方的逻辑，说明此时的data已经发生了变异，如果此时再发生自定义的变化，那么会影响覆盖率引导，fuzzer不知道修改了什么。

比如说fuzzer生成的data是"123456"，但是这里被这里修改成了"FUCK"，那么这里得到的路径反馈是基于"FUCK"而不是"123456"，这个就造成了问题

为什么上方使用RegisterPostProcessor不会这样，看下面的执行流程图

```text 
RegisterPostProcessor 的流程:
Fuzzer 变异 → Post Processor 修改 → 计算覆盖率 → 保存有趣的输入
              ↑ 这里修改!

手动 if 的流程:
Fuzzer 变异 → 计算覆盖率 → 你的代码修改 → 执行目标
                            ↑ 这里修改,但 fuzzer 已经记录了错误的覆盖率
```


第一次调用DEFINE\_PROTO\_FUZZER时的执行流程

```text 
Fuzzer 变异 → 生成 message → 调用 DEFINE_PROTO_FUZZER
                                      ↓
                              注册 Post Processor
                                      ↓
                                   return (不执行 FuzzTEST)
```


第二次调用DEFINE\_PROTO\_FUZZER时的执行流程

```markdown 
Fuzzer 变异 → Post Processor 修改 → 生成最终 message → 调用 DEFINE_PROTO_FUZZER
              (这里 b 被改成 "flyyy" 或 "yyylf")              ↓
                                                      跳过注册部分
                                                              ↓
                                                      ProtobufTodata(message)
                                                              ↓
                                                      FuzzTEST(...) ← 执行目标
```


## AFL++使用自定义变异策略

### AFL++环境准备

首先得把AFL++给编译一下，我这里只采用源码fuzz，所以为了节省时间就使用了source-only

```bash 
$ git clone https://github.com/AFLplusplus/AFLplusplus
$ cd AFLplusplus
$ make source-only

```


### 部分源码分析

阅读官方的doc：[https://aflplus.plus/docs/custom\_mutators/#custom-mutation](https://aflplus.plus/docs/custom_mutators/#custom-mutation "https://aflplus.plus/docs/custom_mutators/#custom-mutation")，寻找我们需要使用的C语言的API，同时也提供了python版本

```c 
void *afl_custom_init(afl_state_t *afl, unsigned int seed);
size_t afl_custom_fuzz(void *data, unsigned char *buf, size_t buf_size, unsigned char **out_buf, unsigned char *add_buf, size_t add_buf_size, size_t max_size);
void afl_custom_deinit(void *data);
size_t afl_custom_post_process(void *data, unsigned char *buf, size_t buf_size, unsigned char **out_buf);

```


使用方法也很简单，将需要的自定义逻辑编译成so

```bash 
gcc -shared -Wall -O3 example.c -o example.so
```


设置环境变量为so的路径即可

```bash 
export AFL_CUSTOM_MUTATOR_LIBRARY="/full/path/to/example_first.so;/full/path/to/example_second.so"
```


一般来说使用自定义变异的时候就不启用trim了，这个会破坏我们的样本，所以可以通过设置`export AFL_DISABLE_TRIM=1`

看过API和使用方法之后，之后可以大致看一下这些API在源码里是怎么调用的

调用栈如下

```javascript 
………
  setup_custom_mutators
    load_custom_mutator
      dlopen

```


- setup\_custom\_mutators
  - 这里会通过";"来分割so的路径，然后逐个调用load\_custom\_mutator

```c 
void setup_custom_mutators(afl_state_t *afl) {

  /* Try mutator library first */
  struct custom_mutator *mutator;
  u8                    *fn = afl->afl_env.afl_custom_mutator_library;
  u32                    prev_mutator_count = 0;

  if (fn) {

    if (afl->limit_time_sig && afl->limit_time_sig != -1)
      FATAL(
          "MOpt and custom mutator are mutually exclusive. We accept pull "
          "requests that integrates MOpt with the optional mutators "
          "(custom/redqueen/...).");

    u8 *fn_token = (u8 *)strsep((char **)&fn, ";:,");

    if (likely(!fn_token)) {

      mutator = load_custom_mutator(afl, fn);
      list_append(&afl->custom_mutator_list, mutator);
      afl->custom_mutators_count++;

    } else {

      while (fn_token) {

        if (*fn_token) {  // strsep can be empty if ";;"

          if (afl->not_on_tty && afl->debug)
            SAYF("[Custom] Processing: %s\n", fn_token);
          prev_mutator_count = afl->custom_mutators_count;
          mutator = load_custom_mutator(afl, fn_token);
          list_append(&afl->custom_mutator_list, mutator);
          afl->custom_mutators_count++;
          if (prev_mutator_count > afl->custom_mutators_count)
            FATAL("Maximum Custom Mutator count reached.");
          fn_token = (u8 *)strsep((char **)&fn, ";:,");

        }

      }

    }
```


- load\_custom\_mutator
  - 接着通过dlopen打开so文件， 然后通过dlsym获取各个函数，最后完成初始化，流程还是很简单的

```c 
struct custom_mutator *load_custom_mutator(afl_state_t *afl, const char *fn) {

  void                  *dh;
  struct custom_mutator *mutator = ck_alloc(sizeof(struct custom_mutator));

  if (memchr(fn, '/', strlen(fn))) {

    mutator->name_short = strdup(strrchr(fn, '/') + 1);

  } else {

    mutator->name_short = strdup(fn);

  }

  if (strlen(mutator->name_short) > 22) { mutator->name_short[21] = 0; }

  mutator->name = fn;
  ACTF("Loading custom mutator library from '%s'...", fn);

  dh = dlopen(fn, RTLD_NOW);
  if (!dh) FATAL("%s", dlerror());
  mutator->dh = dh;
  …………
```


通过查询AFL++项目里的一些example，可以得知这些函数的用法，主要位于这个目录下

```markdown 
➜  custom_mutators git:(stable) tree ./ -L 1
./
├── Android.bp
├── README.md
├── aflpp
├── aflpp_tritondse
├── atnwalk
├── autotokens
├── custom_send_tcp
├── examples
├── gramatron
├── grammar_mutator
├── guifuzz
├── honggfuzz
├── libafl_base
├── libfuzzer
├── libprotobuf-mutator-example
├── radamsa
├── rust
├── symcc
├── symqemu
└── zmq

18 directories, 2 files
➜  custom_mutators git:(stable) 

```


简单的分析下example，首先需要注意的是头文件的部分，这个后续写makefile需要注意到

```c 
// You need to use -I/path/to/AFLplusplus/include -I.
#include "afl-fuzz.h"
```


mutator的结构体，这个例子用了很多的功能，包括trim和post\_process。其中的mutated\_out是用于存储fuzz data的

```c 
typedef struct my_mutator {

  afl_state_t *afl;

  // any additional data here!
  size_t trim_size_current;
  int    trimmming_steps;
  int    cur_step;

  u8 *mutated_out, *post_process_buf, *trim_buf;

} my_mutator_t;
```


afl\_custom\_init：

afl\_state\_t \*afl是一个全局的指针，所以这里不需要特别关注，函数体的主要逻辑是为我们创建的结构体分配内存，同时赋值 data->afl = afl，然后返回data

```c 
/**
 * Initialize this custom mutator
 *
 * @param[in] afl a pointer to the internal state object. Can be ignored for
 * now.
 * @param[in] seed A seed for this mutator - the same seed should always mutate
 * in the same way.
 * @return Pointer to the data object this custom mutator instance should use.
 *         There may be multiple instances of this mutator in one afl-fuzz run!
 *         Return NULL on error.
 */
my_mutator_t *afl_custom_init(afl_state_t *afl, unsigned int seed) {

  srand(seed);  // needed also by surgical_havoc_mutate()

  my_mutator_t *data = calloc(1, sizeof(my_mutator_t));
  if (!data) {

    perror("afl_custom_init alloc");
    return NULL;

  }

  if ((data->mutated_out = (u8 *)malloc(MAX_FILE)) == NULL) {

    perror("afl_custom_init malloc");
    return NULL;

  }

  if ((data->post_process_buf = (u8 *)malloc(MAX_FILE)) == NULL) {

    perror("afl_custom_init malloc");
    return NULL;

  }

  if ((data->trim_buf = (u8 *)malloc(MAX_FILE)) == NULL) {

    perror("afl_custom_init malloc");
    return NULL;

  }

  data->afl = afl;

  return data;

}
```


afl\_custom\_fuzz:

这里主要就是执行变异的拷贝，为后续的fuzz提供数据。下方的command是前面定义的结构体，out\_buf的值存储了out的指针值，也就是保存了out的指针值

```c 
static const char *commands[] = {

    "GET",
    "PUT",
    "DEL",

};

…………………………
/**
 * Perform custom mutations on a given input
 *
 * (Optional for now. Required in the future)
 *
 * @param[in] data pointer returned in afl_custom_init for this fuzz case
 * @param[in] buf Pointer to input data to be mutated
 * @param[in] buf_size Size of input data
 * @param[out] out_buf the buffer we will work on. we can reuse *buf. NULL on
 * error.
 * @param[in] add_buf Buffer containing the additional test case
 * @param[in] add_buf_size Size of the additional test case
 * @param[in] max_size Maximum size of the mutated output. The mutation must not
 *     produce data larger than max_size.
 * @return Size of the mutated output.
 */
size_t afl_custom_fuzz(my_mutator_t *data, uint8_t *buf, size_t buf_size,
                       u8 **out_buf, uint8_t *add_buf,
                       size_t add_buf_size,  // add_buf can be NULL
                       size_t max_size) {

  // Make sure that the packet size does not exceed the maximum size expected by
  // the fuzzer
  size_t mutated_size = DATA_SIZE <= max_size ? DATA_SIZE : max_size;

  memcpy(data->mutated_out, buf, buf_size);

  // Randomly select a command string to add as a header to the packet
  memcpy(data->mutated_out, commands[rand() % 3], 3);

  if (mutated_size > max_size) { mutated_size = max_size; }

  *out_buf = data->mutated_out;
  return mutated_size;

}
```


afl\_custom\_deinit:

这里就是清空之前分配的内存，防止内存泄漏

```c 
/**
 * Deinitialize everything
 *
 * @param data The data ptr from afl_custom_init
 */
void afl_custom_deinit(my_mutator_t *data) {

  free(data->post_process_buf);
  free(data->mutated_out);
  free(data->trim_buf);
  free(data);

}

```


其中afl\_custom\_post\_process的作用记录一下，虽然这次实践并没有使用到。这个API主要用于对变异之后的数据进行一个规整，可以加上自己的一些判断，比如说验证语法的正确性，协议数据的合理性…………

需要特别注意的地方是，如果这个API里的校验流程特别耗时间，则会降低fuzz的效率

### 实践

我这里还是想要通过ASAN的方式去验证crash，所以用clang++编译，同时加上-fsanitize=address -g参数

让ai随便写了一个vuln.cc

```c++ 
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <input_file>\n", argv[0]);
        return 1;
    }
    
    // 读取输入文件
    FILE *fp = fopen(argv[1], "rb");
    if (!fp) return 1;
    
    fseek(fp, 0, SEEK_END);
    size_t size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    
    uint8_t *data = (uint8_t *)malloc(size);
    fread(data, 1, size, fp);
    fclose(fp);
    
    if (size < 4) {
        free(data);
        return 0;
    }
    
    // 解析 protobuf 数据
    uint32_t a;
    memcpy(&a, data, sizeof(a));
    
    size_t string_len = size - 4;
    const uint8_t *string_data = data + 4;
    
    // 漏洞：当 a == 1 时，复制到小缓冲区
    if (a == 0x01) {
        char buffer[16];  // 只有 16 字节
        memcpy(buffer, string_data, string_len);  // ❌ 溢出！
        printf("Buffer: %s\n", buffer);
    }
    
    free(data);
    return 0;
}
```


接着编写afl\_lpm\_mutator.cc，首先定义了一个结构体

```c 
typedef struct my_mutator {
    afl_state_t *afl;
    u8 *mutator_buf;
    size_t mutator_buf_size;
} my_mutator_t;
```


接着ProtobufTodata函数和上面的例子还是一样的，将结构化的数据转化为字节流

由于的我的为.cc文件，并且AFL++的接口都是提供C语言，所以我下面的所有函数功能都需要在`extern "C" {……}` 中，这个就是对内采用部分的C++语言实现，对外暴露为C语言的接口

- afl\_custom\_fuzz
  - 我这里用了PLM的Mutator，接着通过ParseFromArray将buf转化为结构化数据，如果这里的数据无法转化为结构化数据，说明是有问题的，因此会进入到下面的逻辑，随机赋值一个数+设定死一个string
  - 下面就是正常的数据转化和拷贝，内存的扩容……

```c++ 
size_t afl_custom_fuzz(my_mutator_t *data, uint8_t *buf, size_t buf_size,
    u8 **out_buf, uint8_t *add_buf,
    size_t add_buf_size, size_t max_size) {
    

    static protobuf_mutator::Mutator mutator;

    TEST message;

    if (buf_size > 0 && message.ParseFromArray(buf, buf_size)) {
        mutator.Mutate(&message, max_size);
    } else {
        message.set_a(rand() % 305);
        message.set_b("test_string");
    }

    if (rand() % 2 == 0) {
    message.set_b("flyyy");
    }

    std::string raw_data = ProtobufTodata(message);

    size_t output_size = raw_data.size();
    if (output_size > max_size) {
    output_size = max_size;
    }

    if (output_size > data->mutator_buf_size) {
    data->mutator_buf = (u8 *)realloc(data->mutator_buf, output_size);
    data->mutator_buf_size = output_size;
    }

    memcpy(data->mutator_buf, raw_data.c_str(), output_size);

    *out_buf = data->mutator_buf;
    return output_size;
}
```


剩下的两个函数就很简单了，为我们的结构体分配内存/流程结束之后释放内存

```c 
my_mutator_t *afl_custom_init(afl_state_t *afl, unsigned int seed) {
    srand(seed);
    my_mutator_t *data = (my_mutator_t *)calloc(1, sizeof(my_mutator_t));
    if (!data) {

        perror("afl_custom_init alloc");
        return NULL;
    
    }
    data->mutator_buf = (u8 *)calloc(1, MAX_FILE);
    if (!data->mutator_buf) {
        perror("afl_custom_init malloc");
        return NULL;
    }
    data->afl = afl;
    data->mutator_buf_size = MAX_FILE;
    return data;
}

void afl_custom_deinit(my_mutator_t *data) {
    free(data->mutator_buf);
    free(data);
}

```


头文件里多了一个`#include "afl-fuzz.h"` 所以需要加上这个的路径，这次fuzz使用的是AFL++，因此也不使用libfuzz的头文件，只使用LPM的Mutator，所以最后的代码如下

```c++ 
#include <iostream>
#include <sstream>
#include <cstring>
#include <cstdlib>
#include <string>
#include <fstream>

#include "afl-fuzz.h"
#include "test.pb.h"
#include "src/mutator.h"

typedef struct my_mutator {
    afl_state_t *afl;
    u8 *mutator_buf;
    size_t mutator_buf_size;
} my_mutator_t;

std::string ProtobufTodata(TEST message){
    std::stringstream ss;
    const auto& field_1 = message.a();
    const auto& field_2 = message.b();

    ss.write(reinterpret_cast<const char*>(&field_1), sizeof(field_1));

    if (field_2.size() > 0) {
        ss.write(field_2.c_str(), field_2.size());
    }

    std::string res = ss.str();

    if (const char *dump_path = getenv("LPM_DUMP_PATH")) {
        std::ofstream dump_file(dump_path, std::ios::binary);
        dump_file.write(res.data(), res.size());
        dump_file.close();
    }

    return res;
}

extern "C" {

my_mutator_t *afl_custom_init(afl_state_t *afl, unsigned int seed) {
    srand(seed);
    my_mutator_t *data = (my_mutator_t *)calloc(1, sizeof(my_mutator_t));
    if (!data) {

        perror("afl_custom_init alloc");
        return NULL;
    
    }
    data->mutator_buf = (u8 *)calloc(1, MAX_FILE);
    if (!data->mutator_buf) {
        perror("afl_custom_init malloc");
        return NULL;
    }
    data->afl = afl;
    data->mutator_buf_size = MAX_FILE;
    return data;
}





size_t afl_custom_fuzz(my_mutator_t *data, uint8_t *buf, size_t buf_size,
    u8 **out_buf, uint8_t *add_buf,
    size_t add_buf_size, size_t max_size) {
    

    static protobuf_mutator::Mutator mutator;

    TEST message;

    if (buf_size > 0 && message.ParseFromArray(buf, buf_size)) {
        mutator.Mutate(&message, max_size);
    } else {
        message.set_a(rand() % 305);
        message.set_b("test_string");
    }

    if (rand() % 2 == 0) {
    message.set_b("flyyy");
    }

    std::string raw_data = ProtobufTodata(message);

    size_t output_size = raw_data.size();
    if (output_size > max_size) {
    output_size = max_size;
    }

    if (output_size > data->mutator_buf_size) {
    data->mutator_buf = (u8 *)realloc(data->mutator_buf, output_size);
    data->mutator_buf_size = output_size;
    }

    memcpy(data->mutator_buf, raw_data.c_str(), output_size);

    *out_buf = data->mutator_buf;
    return output_size;
}



void afl_custom_deinit(my_mutator_t *data) {
    free(data->mutator_buf);
    free(data);
}


}
```


Makefile的内容如下

```makefile 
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
INC_FLAGS       = -I$(PB_SRC_DIR) -I$(LPM_DIR) -I$(AFLPP_DIR)/include
        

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
```


这里有一个坑点，由于我之前没有编译成so的需求，所以之前编译LPM的时候编译选项里没有`-fPIC` ，所以这里需要用如下指令重新编译一下

```bash 
cmake .. -GNinja -DCMAKE_C_COMPILER=clang-14 -DCMAKE_CXX_COMPILER=clang++-14 -DCMAKE_POSITION_INDEPENDENT_CODE=ON  -DCMAKE_BUILD_TYPE=Debug
ninja
```


同时这里也将官方doc上的编译选项加上去`-shared -Wall -O3 `，执行make之后如下

![](https://cdn.jsdelivr.net/gh/f1lyyy/blog_photo@main/libprotobuf-mutator-training/image_XnGujruL3z.png)

下面就是开始调用AFL++进行fuzz

先随便给个样本

```yaml 
➜  4 cat ./input_dir/seed1 
a: 7
b: "aaaa"
➜  4 
```


执行make fuzz之后，基本上秒出crash

![](https://cdn.jsdelivr.net/gh/f1lyyy/blog_photo@main/libprotobuf-mutator-training/image_uJetw-oVtO.png)

将crash样本喂给vuln函数，就可以得到asan的分析结果

![](https://cdn.jsdelivr.net/gh/f1lyyy/blog_photo@main/libprotobuf-mutator-training/image_BD08XW5fi2.png)

- 发生了stack-buffer-overflow
- 调用栈在T0线程，也就是主线程。接着关注源码的crash位置就可以了，#1 0x64b78233f85b in main /home/flyyy/workspace/fuzz/libprotobuf/learning/4/vuln.cc:39:9
- 分析栈上数据\[32, 48) 'buffer' (line 38)，这里的意思就是说这个对象大小应该是48-32=16

下方红框处就是这个对象的位置，但是已经越界到了右侧，说明发生了栈溢出

![](https://cdn.jsdelivr.net/gh/f1lyyy/blog_photo@main/libprotobuf-mutator-training/image_OCLFSWGX9j.png)
