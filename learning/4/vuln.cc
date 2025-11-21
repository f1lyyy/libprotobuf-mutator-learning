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