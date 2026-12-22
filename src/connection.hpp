#pragma once

#ifndef PT_CONNECTION_HPP
#define PT_CONNECTION_HPP

#include <arpa/inet.h>
#include <netinet/in.h>

#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "linkcode.hpp"
#include "logging/logger.hpp"
#include "message.hpp"
#include "types.h"

#ifndef PT_ENUM
#define PT_ENUM(x) x,
#endif

#ifndef PT_ESTR
#define PT_ESTR(x) #x,
#endif

#ifdef PT_CONSTATE_ENUM
#undef PT_CONSTATE_ENUM
#endif

#define PT_CONSTATE_ENUM(FN)                                                   \
  FN(DISCONNECTED)                                                             \
  FN(CONNECTED)                                                                \
  FN(ERROR)

namespace pt::network {

class mgr {
public:
  class connection {
  public:
    enum state { PT_CONSTATE_ENUM(PT_ENUM) };
    static constexpr std::string_view state_s[] = {PT_CONSTATE_ENUM(PT_ESTR)};

  private:
    static pt_conn_id c_ctr;

    enum state state = DISCONNECTED;

  protected:
    uint32_t id;
    inline int set_state(enum state ns) {
      mgr::event::trigger(
          logging::logger::INFO,
          std::format("Connection 0x{:X} state changed from {} to {}", this->id,
                      state_s[this->state], state_s[ns]));
      return (this->state = ns);
    }
    connection();

    SOCKET sock = -1;
    static uint32_t pubip;
    std::unique_ptr<linkcode> peer = NULL;

  public:
    static uint32_t get_pubip();
    static const inline std::string get_pubip_s() {
      struct in_addr addr = {connection::get_pubip()};
      return std::string(inet_ntoa(addr));
    }
  };

  class event {
    const pt::logging::logger::type type;
    const std::chrono::time_point<std::chrono::system_clock> ts;
    const std::string_view msg;

  public:
    event(pt::logging::logger::type type, const std::string_view &msg)
        : type(type), msg(msg), ts(std::chrono::system_clock::now()) {}

    inline const typeof(event::msg) get_msg() { return this->msg; }
    inline const typeof(event::ts) get_ts() { return this->ts; }
    inline const typeof(event::type) get_type() { return this->type; }

    static inline int trigger(typeof(event::type) type,
                              typeof(event::msg) &msg) {
      return mgr::get_instance()->handle_event(
          std::move(std::make_unique<event>(type, msg)));
    }
  };

private:
  using ltype = pt::logging::logger::type;
  static std::shared_ptr<mgr> instance;
  pt::logging::logger logger;

  std::unordered_map<pt_conn_id, connection> conns;
  std::mutex conn_l;
  std::priority_queue<pt::message<std::string>> msg_q;
  std::mutex msg_q_l;

  std::queue<std::unique_ptr<event>> event_q;
  std::mutex event_q_l;

  std::thread poll_w;
  std::vector<std::thread> msg_w;
  std::vector<std::thread> event_w;

  int new_msg_w();

  int msg_w_f();

  int new_evt_w();

  int evt_w_f();

public:
  static inline std::shared_ptr<mgr> get_instance() {
    return instance == NULL ? (instance = std::make_shared<mgr>()) : instance;
  }

  int handle_event(std::unique_ptr<event> event);

  int pcs_msg(pt::message<std::string> msg);
  template <typename S, typename T>
  std::future<std::unique_ptr<pt::message<T>>>
  send_msg(std::unique_ptr<pt::message<T>> msg);

  mgr() : logger("Con Manager") {
    this->logger.log<ltype::INFO, 1>("Starting Connection Manager");
  }
};

} // namespace pt::network

#endif
