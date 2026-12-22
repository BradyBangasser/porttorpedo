#include "logger.hpp"

std::mutex pt::logging::logger::p_lock = std::mutex();
