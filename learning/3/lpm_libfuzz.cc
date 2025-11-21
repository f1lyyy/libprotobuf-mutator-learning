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