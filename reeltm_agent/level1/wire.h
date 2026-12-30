#pragma once

#include <arpa/inet.h>
#include <stdint.h>

namespace reeltm_level1 {

constexpr uint8_t PACKET_TYPE_INT8 = 0;
constexpr uint8_t PACKET_TYPE_INT16 = 1;
constexpr uint8_t PACKET_TYPE_INT32 = 2;
constexpr uint8_t PACKET_TYPE_INT64 = 3;
constexpr uint8_t PACKET_TYPE_STRING = 4;
constexpr uint8_t PACKET_TYPE_BINARY = 5;
constexpr int PACKET_SIZE = 1472;

// The shared table stores native values. Only the packed form goes on the wire.
struct t_index {
    uint16_t pos;
    uint32_t data_tag;
    uint8_t data_type;
};

#pragma pack(push, 1)
struct t_index_packed {
    uint16_t pos;
    uint32_t data_tag;
    uint8_t data_type;
};

struct t_packet_index_pointer {
    uint16_t offset;
    uint16_t count;
};
#pragma pack(pop)

static_assert(sizeof(t_packet_index_pointer) == 4, "wire header must be four bytes");
static_assert(sizeof(t_index_packed) == 7, "wire index must be seven bytes");

inline t_index_packed encode_index(const t_index &entry) {
    return {htons(entry.pos), htonl(entry.data_tag), entry.data_type};
}

inline t_packet_index_pointer encode_header(uint16_t offset, uint16_t count) {
    return {htons(offset), htons(count)};
}

// Extracted from packet::add_data. Only a frame boundary resets the tag set.
// A packet split leaves previously observed tags active until that boundary.
enum class admission { append, duplicate, split_packet, next_frame };

inline admission classify_record(long long elapsed, long long interval, bool duplicate, bool fits) {
    if (elapsed >= interval) return admission::next_frame;
    if (duplicate) return admission::duplicate;
    return fits ? admission::append : admission::split_packet;
}

}  // namespace reeltm_level1
