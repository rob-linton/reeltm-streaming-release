#pragma once

#include "reeltm_agent/level1/wire.h"
#include <cstring>
#include <functional>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <vector>

namespace reeltm_level1 {

using bytes = std::vector<uint8_t>;

struct reading {
    uint32_t tag;
    int32_t value;

    bool operator==(const reading &rhs) const {
        return tag == rhs.tag && value == rhs.value;
    }
};

constexpr size_t header_bytes = sizeof(t_packet_index_pointer);
constexpr size_t record_bytes = sizeof(int32_t) + sizeof(t_index_packed);
constexpr size_t max_records = (PACKET_SIZE - header_bytes) / record_bytes;

// Keep the wire format and admission rules from the agent. This single-writer
// adapter replaces named shared memory with buffers owned by one process.
class frame_writer {
public:
    using sink = std::function<void(const bytes &)>;

    frame_writer(long long interval_ms, sink send)
        : interval_(interval_ms), send_(std::move(send)), data_(header_bytes) {
        if (interval_ <= 0 || !send_) throw std::invalid_argument("invalid writer settings");
        data_.reserve(PACKET_SIZE);
        index_.reserve(max_records);
    }

    bool add(long long time_ms, reading item) {
        if (time_ms < last_) throw std::invalid_argument("time moved backwards");
        last_ = time_ms;
        if (seen_.empty()) started_ = time_ms;
        const auto action = classify_record(time_ms - started_, interval_,
                                            seen_.count(item.tag) != 0,
                                            index_.size() < max_records);
        switch (action) {
        case admission::next_frame:
            flush();
            started_ = time_ms;
            break;
        case admission::duplicate:
            return false;
        case admission::split_packet:
            emit();
            break;
        case admission::append:
            break;
        }

        seen_.insert(item.tag);
        index_.push_back(encode_index({static_cast<uint16_t>(data_.size()), item.tag,
                                       PACKET_TYPE_INT32}));
        const uint32_t word = htonl(static_cast<uint32_t>(item.value));
        const auto *start = reinterpret_cast<const uint8_t *>(&word);
        data_.insert(data_.end(), start, start + sizeof(word));
        return true;
    }

    // An explicit flush closes the frame. Packet splits keep the seen set.
    void flush() {
        emit();
        seen_.clear();
    }

private:
    void emit() {
        if (index_.empty()) return;
        const auto header = encode_header(static_cast<uint16_t>(data_.size()),
                                          static_cast<uint16_t>(index_.size()));
        std::memcpy(data_.data(), &header, sizeof(header));
        const auto *start = reinterpret_cast<const uint8_t *>(index_.data());
        data_.insert(data_.end(), start, start + index_.size() * sizeof(t_index_packed));
        try {
            send_(data_);
        } catch (...) {
            // Keep the frame for an explicit retry, without its temporary index.
            data_.resize(ntohs(header.offset));
            throw;
        }
        data_.resize(header_bytes);
        index_.clear();
    }

    long long interval_;
    sink send_;
    long long last_ = 0;
    long long started_ = 0;
    bytes data_;
    std::vector<t_index_packed> index_;
    std::unordered_set<uint32_t> seen_;
};

// The demonstration deliberately accepts only the fixed-width int32 subset.
inline std::vector<reading> decode(const bytes &packet) {
    if (packet.size() < header_bytes || packet.size() > PACKET_SIZE)
        throw std::invalid_argument("invalid datagram length");
    t_packet_index_pointer header;
    std::memcpy(&header, packet.data(), sizeof(header));
    const size_t offset = ntohs(header.offset);
    const size_t count = ntohs(header.count);
    if (!count || offset != header_bytes + count * sizeof(int32_t) ||
        packet.size() != header_bytes + count * record_bytes)
        throw std::invalid_argument("inconsistent index dimensions");

    std::vector<reading> result;
    result.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        t_index_packed entry;
        std::memcpy(&entry, packet.data() + offset + i * sizeof(entry), sizeof(entry));
        const size_t pos = ntohs(entry.pos);
        if (entry.data_type != PACKET_TYPE_INT32 || pos != header_bytes + i * sizeof(int32_t))
            throw std::invalid_argument("unexpected record type or position");
        uint32_t raw;
        std::memcpy(&raw, packet.data() + pos, sizeof(raw));
        raw = ntohl(raw);
        int32_t value;
        std::memcpy(&value, &raw, sizeof(value));
        result.push_back({ntohl(entry.data_tag), value});
    }
    return result;
}

}  // namespace reeltm_level1
