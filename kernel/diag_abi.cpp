#include <stdint.h>

extern "C" uint32_t caelum_cpp_probe(uint32_t value) {
    return value ^ 0xCA31C0DEU;
}
