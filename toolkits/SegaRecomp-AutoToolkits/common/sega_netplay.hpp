#pragma once
#include <array>
#include <cstdint>
#include <cstdio>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using SegaSocket = SOCKET;
constexpr SegaSocket SEGA_INVALID_SOCK = INVALID_SOCKET;
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using SegaSocket = int;
constexpr SegaSocket SEGA_INVALID_SOCK = -1;
#endif

struct DreamcastNetplayConfig {
    bool enabled = true;
    const char* dreamcast_live_dns = "46.101.91.123";
    const char* dreamcast_live_host = "dreamcastlive.net";
    uint16_t bba_udp_port = 11463;
    bool emulate_bba_hit0400 = true;
    bool emulate_56k_modem_atdt = true;
};

class SegaUdpNetplayBridge {
    SegaSocket sock_ = SEGA_INVALID_SOCK;

public:
    ~SegaUdpNetplayBridge() { close(); }

    void close() {
        if (sock_ != SEGA_INVALID_SOCK) {
#ifdef _WIN32
            closesocket(sock_);
            WSACleanup();
#else
            ::close(sock_);
#endif
            sock_ = SEGA_INVALID_SOCK;
        }
    }

    bool init(uint16_t port) {
#ifdef _WIN32
        WSADATA wsa{};
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;
#endif
        sock_ = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (sock_ == SEGA_INVALID_SOCK) return false;

        int reuse = 1;
        setsockopt(sock_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse), sizeof(reuse));

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        addr.sin_port = htons(port);
        if (bind(sock_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
            close();
            return false;
        }

#ifdef _WIN32
        u_long nb = 1;
        ioctlsocket(sock_, FIONBIO, &nb);
#else
        fcntl(sock_, F_SETFL, fcntl(sock_, F_GETFL, 0) | O_NONBLOCK);
#endif
        std::printf("[SEGA NETPLAY] Bound non-blocking UDP tunnel on port %u\n", port);
        return true;
    }

    void init_dreamcast_live(const DreamcastNetplayConfig& cfg = {}) {
        if (!cfg.enabled) return;
        init(cfg.bba_udp_port);
        std::printf("[DREAMCAST LIVE] BBA (HIT-0400)=%s | Modem ATDT=%s | DNS=%s (%s)\n",
                    cfg.emulate_bba_hit0400 ? "ON" : "OFF",
                    cfg.emulate_56k_modem_atdt ? "ON" : "OFF",
                    cfg.dreamcast_live_dns,
                    cfg.dreamcast_live_host);
    }
};
