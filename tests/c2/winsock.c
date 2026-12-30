// <winsock2.h>, <ws2tcpip.h>, <bcrypt.h>: the SDK's, or c2's own on a Windows without it: TCP and UDP to itself
#include <stdio.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <bcrypt.h>
#include <string.h>
#pragma comment(lib, "ws2_32")
#pragma comment(lib, "bcrypt")
#define CHECK(x) do { if (!(x)) { printf("line %d: %s (%d)\n", __LINE__, #x, WSAGetLastError()); return 1; } } while (0)
int main(void) {
    WSADATA wsa;
    CHECK(WSAStartup(MAKEWORD(2, 2), &wsa) == 0 && LOBYTE(wsa.wVersion) == 2);
    struct addrinfo hints = {0}, *found = NULL;
    hints.ai_family = AF_INET, hints.ai_socktype = SOCK_STREAM, hints.ai_flags = AI_NUMERICHOST;
    CHECK(getaddrinfo("127.0.0.1", "0", &hints, &found) == 0 && found->ai_family == AF_INET);
    SOCKET l = socket(found->ai_family, found->ai_socktype, found->ai_protocol), c = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP), s;
    int one = 1, n;
    CHECK(l != INVALID_SOCKET && setsockopt(c, IPPROTO_TCP, TCP_NODELAY, (const char *)&one, sizeof one) == 0);
    CHECK(bind(l, found->ai_addr, (int)found->ai_addrlen) == 0 && listen(l, 1) == 0);
    freeaddrinfo(found);
    struct sockaddr_in at;
    n = sizeof at;
    CHECK(getsockname(l, (struct sockaddr *)&at, &n) == 0 && ntohs(at.sin_port) != 0);
    CHECK(connect(c, (struct sockaddr *)&at, sizeof at) == 0);
    CHECK((s = accept(l, NULL, NULL)) != INVALID_SOCKET);
    char text[64];
    CHECK(send(c, "over tcp", 8, 0) == 8 && recv(s, text, sizeof text, 0) == 8 && !memcmp(text, "over tcp", 8));
    SOCKET u = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    memset(&at, 0, sizeof at);
    at.sin_family = AF_INET, at.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    n = sizeof at;
    CHECK(bind(u, (struct sockaddr *)&at, sizeof at) == 0 && getsockname(u, (struct sockaddr *)&at, &n) == 0);
    u_long on = 1;
    CHECK(ioctlsocket(u, FIONBIO, &on) == 0);
    CHECK(recv(u, text, sizeof text, 0) == SOCKET_ERROR && WSAGetLastError() == WSAEWOULDBLOCK);
    CHECK(sendto(u, "over udp", 8, 0, (struct sockaddr *)&at, sizeof at) == 8);
    fd_set set;
    FD_ZERO(&set);
    FD_SET(u, &set);
    struct timeval wait = {2, 0};
    CHECK(select(0, &set, NULL, NULL, &wait) == 1 && FD_ISSET(u, &set));
    struct sockaddr_in from;
    n = sizeof from;
    CHECK(recvfrom(u, text, sizeof text, 0, (struct sockaddr *)&from, &n) == 8 && from.sin_port == at.sin_port);
    char name[INET6_ADDRSTRLEN];
    struct in6_addr six;
    CHECK(inet_ntop(AF_INET, &from.sin_addr, name, sizeof name) && !strcmp(name, "127.0.0.1"));
    CHECK(inet_pton(AF_INET6, "::1", &six) == 1 && !memcmp(&six, &in6addr_loopback, sizeof six));
    FD_CLR(u, &set);
    CHECK(set.fd_count == 0 && shutdown(c, SD_BOTH) == 0);
    closesocket(l), closesocket(c), closesocket(s), closesocket(u);
    unsigned char a[16] = {0}, b[16] = {0};
    CHECK(BCRYPT_SUCCESS(BCryptGenRandom(NULL, a, 16, BCRYPT_USE_SYSTEM_PREFERRED_RNG)) && memcmp(a, b, 16));
    WSACleanup();
    puts("ok");
    return 0;
}
#else
int main(void) { puts("ok"); return 0; }
#endif
