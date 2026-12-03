#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#define SADDR struct sockaddr
#define SLEN sizeof(struct sockaddr_in)

int main(int argc, char **argv) {
  if (argc != 4) {
    std::printf("usage: %s <IPaddress of server> <PORT> <BUFSIZE>\n", argv[0]);
    std::exit(1);
  }

  int port    = std::atoi(argv[2]);
  int bufsize = std::atoi(argv[3]);
  if (bufsize <= 0) {
    std::printf("BUFSIZE must be positive\n");
    std::exit(1);
  }

  std::vector<char> sendline(bufsize);
  std::vector<char> recvline(bufsize + 1);

  struct sockaddr_in servaddr{};
  servaddr.sin_family = AF_INET;
  servaddr.sin_port   = htons(port);

  if (inet_pton(AF_INET, argv[1], &servaddr.sin_addr) <= 0) {
    perror("inet_pton problem");
    std::exit(1);
  }

  int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
  if (sockfd < 0) {
    perror("socket problem");
    std::exit(1);
  }

  // тайм-аут на приём, чтобы не висеть вечно при потере пакета
  struct timeval tv{ .tv_sec = 2, .tv_usec = 0 };
  setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

  using clock = std::chrono::steady_clock;

  std::printf("Enter string\n");

  ssize_t n;
  while ((n = read(0, sendline.data(), bufsize)) > 0) {
    auto t_start = clock::now();

    if (sendto(sockfd, sendline.data(), n, 0,
               (SADDR *)&servaddr, SLEN) == -1) {
      perror("sendto problem");
      std::exit(1);
    }

    ssize_t got = recvfrom(sockfd, recvline.data(), bufsize, 0, nullptr, nullptr);

    auto t_end = clock::now();

    if (got == -1) {
      perror("recvfrom problem / timeout");
      continue;
    }

    auto rtt = std::chrono::duration_cast<std::chrono::nanoseconds>(t_end - t_start);

    recvline[bufsize] = '\0';
    std::printf("REPLY FROM SERVER= %s\n", recvline.data());
    std::printf("[UDP client] time = %ld ns (%.3f ms)\n",
                static_cast<long>(rtt.count()),
                std::chrono::duration<double, std::milli>(rtt).count());
  }

  close(sockfd);
  return 0;
}