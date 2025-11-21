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