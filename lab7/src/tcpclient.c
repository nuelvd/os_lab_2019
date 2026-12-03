#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#define SADDR struct sockaddr
#define SIZE sizeof(struct sockaddr_in)

int main(int argc, char *argv[]) {
  if (argc < 4) {
    std::printf("Usage: %s <IP> <PORT> <BUFSIZE>\n", argv[0]);
    std::exit(1);
  }

  int port    = std::atoi(argv[2]);
  int bufsize = std::atoi(argv[3]);
  if (bufsize <= 0) {
    std::printf("BUFSIZE must be positive\n");
    std::exit(1);
  }

  std::vector<char> buf(bufsize);
  char ack[16] = {0};

  struct sockaddr_in servaddr{};
  servaddr.sin_family = AF_INET;
  servaddr.sin_port   = htons(port);

  if (inet_pton(AF_INET, argv[1], &servaddr.sin_addr) <= 0) {
    perror("bad address");
    std::exit(1);
  }

  int fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) {
    perror("socket creating");
    std::exit(1);
  }

  if (connect(fd, (SADDR *)&servaddr, SIZE) < 0) {
    perror("connect");
    std::exit(1);
  }

  using clock = std::chrono::steady_clock;

  write(1, "Input message to send\n", 22);

  ssize_t nread;
  while ((nread = read(0, buf.data(), bufsize)) > 0) {
    auto t_start = clock::now();

    if (write(fd, buf.data(), nread) < 0) {
      perror("write");
      std::exit(1);
    }

    ssize_t ack_len = read(fd, ack, sizeof(ack) - 1);
    auto t_end = clock::now();

    if (ack_len <= 0) {
      perror("ack read");
      std::exit(1);
    }
    ack[ack_len] = '\0';

    auto rtt = std::chrono::duration_cast<std::chrono::nanoseconds>(t_end - t_start);
    std::printf("[TCP client]time = %ld ns (%.3f ms)\n",
                static_cast<long>(rtt.count()),
                std::chrono::duration<double, std::milli>(rtt).count());
  }

  close(fd);
  return 0;
}