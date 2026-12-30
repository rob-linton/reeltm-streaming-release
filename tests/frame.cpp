#include "demo/frame.h"
#include <iostream>

namespace {
using namespace reeltm_level1;

void require(bool valid, const char *reason) {
    if (!valid) throw std::runtime_error(reason);
}

template <typename F>
void reject(F action) {
    try {
        action();
    } catch (const std::invalid_argument &) {
        return;
    }
    throw std::runtime_error("invalid input was accepted");
}

void golden_packet() {
    bytes packet;
    frame_writer writer(20, [&](const bytes &p) { packet = p; });
    writer.add(9, {0x0102abcd, -2});
    writer.flush();
    const bytes golden{
        0x00, 0x08, 0x00, 0x01,                   // index offset and count
        0xff, 0xff, 0xff, 0xfe,                   // signed value
        0x00, 0x04, 0x01, 0x02, 0xab, 0xcd, 0x02  // position, full tag and type
    };
    require(packet == golden, "unexpected byte order or tag width");
    require(decode(golden) == std::vector<reading>{{0x0102abcd, -2}}, "bad golden readback");

    reject([] { decode({}); });
    reject([] { decode(bytes(PACKET_SIZE + 1)); });
    for (const auto index : {1, 3, 9, 14}) {
        auto invalid = golden;
        ++invalid[index];
        reject([&] { decode(invalid); });
    }
    packet.pop_back();
    reject([&] { decode(packet); });
}

void frame_boundary() {
    std::vector<bytes> sent;
    frame_writer writer(20, [&](const bytes &p) { sent.push_back(p); });
    writer.flush();
    require(sent.empty(), "empty flush sent a datagram");
    require(writer.add(10, {0, INT32_MIN}), "lost first reading");
    require(!writer.add(29, {0, 99}), "accepted duplicate before deadline");
    require(writer.add(30, {0, INT32_MAX}), "lost first reading at deadline");
    require(sent.size() == 1, "frame did not roll over");
    require(writer.add(31, {UINT32_MAX, 7}), "lost maximum tag");
    reject([&] { writer.add(30, {2, 10}); });
    writer.flush();
    writer.flush();
    require(sent.size() == 2, "unexpected flush count");
    require(decode(sent.at(0)) == std::vector<reading>{{0, INT32_MIN}}, "minimum value lost");
    require(decode(sent.at(1)) == std::vector<reading>{{0, INT32_MAX}, {UINT32_MAX, 7}},
            "record order or value lost");
    require(writer.add(31, {UINT32_MAX, 8}), "flush did not reset seen tags");
    reject([] { frame_writer invalid(0, [](const bytes &) {}); });
}

void retry_failed_flush() {
    std::vector<bytes> attempts;
    frame_writer writer(20, [&](const bytes &p) {
        attempts.push_back(p);
        if (attempts.size() == 1) throw std::runtime_error("sink unavailable");
    });
    writer.add(0, {7, -4});
    try {
        writer.flush();
        throw std::logic_error("failed sink did not report an error");
    } catch (const std::runtime_error &) {
        // The caller decides whether to retry. The writer keeps this frame.
    }
    require(!writer.add(1, {7, 123}), "failed flush lost duplicate state");
    writer.flush();
    require(attempts.size() == 2 && attempts[0] == attempts[1],
            "retry changed the datagram");
    require(decode(attempts[1]) == std::vector<reading>{{7, -4}}, "retry lost a reading");
    require(writer.add(2, {7, 9}), "successful retry did not close the frame");
    writer.flush();
    require(decode(attempts[2]) == std::vector<reading>{{7, 9}}, "next frame corrupted");
}

void split_preserves_tags() {
    static_assert(max_records == 133, "check packet budget");
    std::vector<bytes> sent;
    frame_writer writer(20, [&](const bytes &p) { sent.push_back(p); });
    for (uint32_t i = 0; i < max_records; ++i)
        require(writer.add(0, {i, static_cast<int32_t>(i)}), "premature duplicate");
    require(sent.empty(), "packet split too early");
    require(!writer.add(1, {0, 1}) && sent.empty(), "duplicate forced a packet split");
    require(writer.add(2, {133, -3}) && sent.size() == 1, "packet failed to split");
    require(!writer.add(3, {0, 5}), "duplicate from earlier packet survived");
    require(writer.add(22, {0, 6}), "new frame did not accept tag");
    writer.flush();
    require(sent.size() == 3, "wrong number of datagrams");
    require(sent.at(0).size() == 1467, "wrong packet size");
    const auto items = decode(sent.at(0));
    require(items.size() == max_records, "bad split index");
    for (uint32_t i = 0; i < items.size(); ++i)
        require(items[i] == reading{i, static_cast<int32_t>(i)}, "bad split payload");
    require(decode(sent.at(1)) == std::vector<reading>{{133, -3}}, "overflow record lost");
    require(decode(sent.at(2)) == std::vector<reading>{{0, 6}}, "next frame lost");
}

}  // namespace

int main() {
    try {
        golden_packet();
        frame_boundary();
        split_preserves_tags();
        retry_failed_flush();
        std::cout << "PASS  wire bytes, invalid packets, frame boundaries, splitting, duplicates and failed flush recovery\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
