#include "lanconnection.hpp"
#include "logging/logger.hpp"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <strings.h>
#include <sys/socket.h>
#include <unistd.h>

using namespace pt::network;

template <> int lanconnection::handshake<true>(SOCKET sock) { return 0; }
template <> int lanconnection::handshake<false>(SOCKET sock) { return 0; }

std::optional<std::thread> lanconnection::con_w = std::nullopt;
SOCKET lanconnection::hsock = -1;

int lanconnection::start() {
  pt::network::mgr::event::trigger(pt::logging::logger::type::INFO,
                                   "Starting LAN Listener");
  struct sockaddr_in addr;

  bzero(&addr, sizeof(addr));

  addr.sin_addr.s_addr = INADDR_ANY;
  addr.sin_port = htons(lanconnection::port);
  addr.sin_family = AF_INET;

  if (lanconnection::con_w == std::nullopt) {
    if ((lanconnection::hsock = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
      // Error event
      return 2;
    }

    if (fcntl(lanconnection::hsock, F_SETFL,
              fcntl(lanconnection::hsock, F_GETFL, 0) | O_NONBLOCK) == -1) {
      // add Error
      return 3;
    }

    if (::bind(lanconnection::hsock, (const struct sockaddr *)&addr,
               sizeof(addr)) == -1) {
      // Add error
      return 4;
    }

    if (::listen(lanconnection::hsock, 5) == -1) {
      // Add error
      return 5;
    }

    pt::network::mgr::event::trigger(pt::logging::logger::type::SUCCESS,
                                     "Started LAN Listener");
    // Add try catch and event log
    lanconnection::con_w = std::thread(&lanconnection::con_handler);
  } else {
    pt::network::mgr::event::trigger(pt::logging::logger::type::WARNING,
                                     "LAN listener already running");
    return 1;
  }

  return 0;
}

int lanconnection::con_handler() {
  SOCKET icon = -1;
  struct pollfd pfd;
  struct sockaddr_in addr;
  socklen_t addr_l = sizeof(addr);

  std::string_view buffer = "Hello!";

  bzero(&addr, sizeof(addr));

  if (lanconnection::hsock == -1)
    return 1;

  pfd.fd = lanconnection::hsock;
  pfd.events = POLLIN;

  while (1) {
    switch (poll(&pfd, 1, 1000)) {
    case -1: {
      return 6;
    }
    case 0: {
      continue;
    }
    }

    if ((icon = accept(lanconnection::hsock, (struct sockaddr *)&addr,
                       &addr_l)) == -1) {
      return 7;
    }

    lanconnection::handshake<true>(icon);
  }

  return 0;
}

lanconnection::lanconnection(pt::linkcode lc) {
  struct sockaddr_in addr = {0};
  socklen_t addr_l = sizeof(addr);

  addr.sin_addr.s_addr = lc.addr;
  addr.sin_port = htons(PT_LAN_PORT);
  addr.sin_family = AF_INET;

  char buffer[32] = {0};

  if ((this->sock = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
    throw 1;
  }

  if (connect(this->sock, (const struct sockaddr *)&addr, addr_l) == -1) {
    this->set_state(ERROR);
    mgr::event::trigger(
        logging::logger::ERROR,
        std::format(
            "Connect 0x{:X} failed to initialize, failed to connect to {}",
            this->id, inet_ntoa(addr.sin_addr)));
    throw 2;
  }

  lanconnection::handshake<false>(this->sock);
  this->set_state(CONNECTED);
}
