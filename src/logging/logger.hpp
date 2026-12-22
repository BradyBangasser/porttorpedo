#pragma once

#ifndef PT_LOGGER
#define PT_LOGGER

#ifndef PT_ENUM
#define PT_ENUM(x) x,
#endif

#ifndef PT_ESTR
#define PT_ESTR(x) #x,
#endif

#ifdef PT_LTYPE_ENUM
#undef PT_LTYPE_ENUM
#endif

#define PT_LTYPE_ENUM(FN)                                                      \
  FN(INFO)                                                                     \
  FN(WARNING)                                                                  \
  FN(ERROR)                                                                    \
  FN(SUCCESS)                                                                  \
  FN(DEBUG)

#ifdef PT_LTYPE_COLOR
#undef PT_LTYPE_COLOR
#endif

#define PT_LTYPE_COLOR 26, 226, 196, 118, 207

#include <format>
#include <mutex>
#include <string>
#include <string_view>

#include <assert.h>
#include <stdio.h>
#include <time.h>

#include <boost/preprocessor.hpp>

namespace pt::logging {
class logger {
private:
  static std::mutex p_lock;
  static constexpr int level = 1;
  std::string_view name;

public:
  enum type { PT_LTYPE_ENUM(PT_ENUM) };
  static constexpr std::string_view type_s[] = {PT_LTYPE_ENUM(PT_ESTR)};
  static constexpr uint8_t type_c[] = {PT_LTYPE_COLOR};

  constexpr logger(const std::string_view name) {
    assert(name.size() <= 16);
    this->name = name;
  }
  logger(std::string_view name, uint32_t tid)
      : logger(std::format("{} #{:X}", name, tid)) {}

  template <enum type T, int L> int log(const std::string_view msg) {
    char buffer[32] = {0};
    time_t ts = 0;
    std::unique_lock<std::mutex> l = std::unique_lock{p_lock, std::defer_lock};

    if constexpr (L < logger::level) {
      return 1;
    }

    ts = time(NULL);

    strftime(buffer, sizeof(buffer), "%Y-%m-%d %TZ", gmtime(&ts));

    l.lock();

    printf("\x1b[1;5m[\x1b[38;5;%dm%-7s\x1b[39m\x1b[22m  %-16s "
           "\x1b[2m%s\x1b[22m\x1b[1;5m]\x1b[22m - "
           "\x1b[38;5;%dm%s\x1b[39m\n",
           type_c[T], logger::type_s[T].data(), this->name.data(), buffer,
           type_c[T], msg.data());

    l.unlock();

    return 0;
  }

#define SW_CS(data)                                                            \
  case type::data:                                                             \
    return this->log<data, 3>(msg);

  inline int log(enum type t, const std::string_view msg) {
    switch (t) { PT_LTYPE_ENUM(SW_CS) }
  }
#undef SW_CS
};
} // namespace pt::logging

#endif
