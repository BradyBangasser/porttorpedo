#include "connection.hpp"
#include <assert.h>
#include <mutex>
#include <sys/socket.h>

#include "pubip.h"

std::shared_ptr<pt::network::mgr> pt::network::mgr::instance = NULL;

pt::network::mgr::connection::connection() {
  mgr::event::trigger(mgr::ltype::INFO, std::string("Creating ") +
                                            std::string(typeid(*this).name()));
}

uint32_t pt::network::mgr::connection::get_pubip() { return ::get_pubip(); }

int pt::network::mgr::handle_event(
    std::unique_ptr<pt::network::mgr::event> event) {
  this->logger.log(event->get_type(), event->get_msg());
  return 0;
}

int pt::network::mgr::evt_w_f() {
  std::unique_lock<typeof(this->event_q_l)> eql{this->event_q_l,
                                                std::defer_lock};
  // Add kill
  while (true) {
    eql.lock();

    if (!this->event_q.empty()) {
      std::unique_ptr<pt::network::mgr::event> evt =
          std::move(this->event_q.front());
      this->event_q.pop();
      eql.unlock();
      this->logger.log(evt->get_type(), evt->get_msg());
    } else {
      eql.unlock();
    }
  }
  return 0;
}
