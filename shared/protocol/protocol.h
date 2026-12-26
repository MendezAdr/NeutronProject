#ifndef AGTL_PROTOCOL_H
#define AGTL_PROTOCOL_H

#include <cstdint>

namespace agtl {

struct CommandHeader {
    uint32_t opcode;
    uint32_t size;
};

} // namespace agtl

#endif // AGTL_PROTOCOL_H
