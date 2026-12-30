#include "frame.h"
#include <cerrno>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>
#include <system_error>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

namespace {

using namespace reeltm_level1;

void check(int result, const char *operation) {
    if (result == -1) throw std::system_error(errno, std::generic_category(), operation);
}

struct udp_socket {
    int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    udp_socket() { check(fd, "socket"); }
    ~udp_socket() { ::close(fd); }
    udp_socket(const udp_socket &) = delete;
    udp_socket &operator=(const udp_socket &) = delete;
};

// The kernel chooses both ports. Only the IPv4 loopback interface is used.
class loopback {
public:
    loopback() {
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        check(::bind(receiver_.fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)), "bind");
        check(::bind(sender_.fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)), "bind");
        socklen_t length = sizeof(address);
        check(::getsockname(receiver_.fd, reinterpret_cast<sockaddr *>(&address), &length),
              "getsockname");
        check(::connect(sender_.fd, reinterpret_cast<sockaddr *>(&address), length), "connect");
        const timeval timeout{2, 0};
        check(::setsockopt(receiver_.fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)),
              "setsockopt");
    }

    bytes transfer(const bytes &packet) {
        const auto sent = ::send(sender_.fd, packet.data(), packet.size(), 0);
        if (sent < 0) check(-1, "send");
        if (static_cast<size_t>(sent) != packet.size()) throw std::runtime_error("short send");
        bytes received(PACKET_SIZE + 1);
        const auto n = ::recv(receiver_.fd, received.data(), received.size(), 0);
        if (n < 0) check(-1, "recv");
        received.resize(static_cast<size_t>(n));
        if (received != packet) throw std::runtime_error("unexpected UDP payload");
        return received;
    }

private:
    udp_socket sender_;
    udp_socket receiver_;
};

void demo() {
    loopback channel;
    size_t packets = 0;
    std::vector<reading> received;
    frame_writer writer(20, [&](const bytes &packet) {
        const auto decoded = decode(channel.transfer(packet));
        std::cout << "datagram " << ++packets << "  " << packet.size() << " bytes";
        for (const auto &item : decoded) {
            std::cout << "  tag " << item.tag << " = " << item.value;
            received.push_back(item);
        }
        std::cout << '\n';
    });
    writer.add(0, {70001, 214});
    writer.add(5, {12, -7});
    if (writer.add(9, {70001, 999})) throw std::runtime_error("duplicate accepted");
    writer.add(20, {70001, 215});
    writer.flush();
    const std::vector<reading> expected{{70001, 214}, {12, -7}, {70001, 215}};
    if (received != expected || packets != 2) throw std::runtime_error("incorrect sample sequence");
    std::cout << "PASS  4 inputs, 1 duplicate suppressed, 3 values verified on UDP loopback\n";
}

void benchmark() {
    loopback channel;
    constexpr size_t frames = 2000;
    constexpr uint32_t per_frame = 64;
    size_t packets = 0;
    frame_writer writer(20, [&](const bytes &packet) {
        const auto items = decode(channel.transfer(packet));
        if (items.size() != per_frame) throw std::runtime_error("unexpected record count");
        for (uint32_t i = 0; i < per_frame; ++i) {
            const reading expected{70000 + i, static_cast<int32_t>(packets * per_frame + i)};
            if (!(items[i] == expected)) throw std::runtime_error("reading mismatch");
        }
        ++packets;
    });
    const auto start = std::chrono::steady_clock::now();
    for (size_t frame = 0; frame < frames; ++frame)
        for (uint32_t i = 0; i < per_frame; ++i)
            writer.add(frame * 20, {70000 + i, static_cast<int32_t>(frame * per_frame + i)});
    writer.flush();
    const auto elapsed = std::chrono::steady_clock::now() - start;
    const double ms = std::chrono::duration<double, std::milli>(elapsed).count();
    if (packets != frames) throw std::runtime_error("lost frame");
    std::cout << std::fixed << std::setprecision(2) << packets << " datagrams, "
              << packets * per_frame << " verified readings in " << ms << " ms, "
              << ms * 1000 / packets << " us/datagram (encode + loopback + decode + verify)\n";
}

}  // namespace

int main(int argc, char **argv) {
    try {
        if (argc == 1) demo();
        else if (argc == 2 && std::string(argv[1]) == "--benchmark") benchmark();
        else {
            std::cerr << "usage: reeltm-demo [--benchmark]\n";
            return 2;
        }
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
