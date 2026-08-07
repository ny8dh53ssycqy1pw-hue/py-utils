#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <number>\n  Accepts decimal (86, 3.14) or hex (0x56)\n", argv[0]);
        return 1;
    }

    const char* input = argv[1];
    bool is_hex = (input[0] == '0' && (input[1] == 'x' || input[1] == 'X'));
    double value;

    if (is_hex) {
        char* end;
        errno = 0;
        unsigned long long uval = strtoull(input, &end, 16);
        if (*end != '\0' || errno == ERANGE) {
            fprintf(stderr, "Invalid hex input: %s\n", input);
            return 1;
        }
        value = (double)uval;
    } else {
        std::string s(input);
        bool is_float_literal = s.find('.') != std::string::npos ||
                                s.find('e') != std::string::npos ||
                                s.find('E') != std::string::npos;
        char* end;
        errno = 0;
        if (is_float_literal) {
            value = strtod(input, &end);
        } else {
            long long ival = strtoll(input, &end, 10);
            value = (double)ival;
        }
        if (*end != '\0' || errno == ERANGE) {
            fprintf(stderr, "Invalid input: %s\n", input);
            return 1;
        }
    }

    printf("Value: %g\n", value);

    // 64-bit double — bytes in memory order
    uint8_t d_bytes[8];
    memcpy(d_bytes, &value, 8);
    printf("64-bit: 0x");
    for (int i = 0; i < 8; i++) printf("%02x", d_bytes[i]);
    printf("\n");

    // 32-bit float — bytes in memory order
    float f = (float)value;
    if (std::isinf(f) && !std::isinf(value)) {
        printf("32-bit: overflow (out of range for float)\n");
    } else {
        uint8_t f_bytes[4];
        memcpy(f_bytes, &f, 4);
        printf("32-bit: 0x");
        for (int i = 0; i < 4; i++) printf("%02x", f_bytes[i]);
        printf("\n");
    }

    return 0;
}
