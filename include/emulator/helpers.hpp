#ifndef HELPERS_HPP
#define HELPERS_HPP

#include <iomanip>
#include <sstream>
#include <string>

template <typename T>
[[nodiscard]] inline std::string to_string(const T& value) noexcept {
  std::ostringstream oss;
  oss << value;
  return oss.str();
}

template <typename S, typename T>
inline void insert_hex(S& stream, const T value, const int width,
                       const bool prefix) noexcept {
  if (prefix) {
    stream << "0x";
  }
  stream << std::hex << std::uppercase << std::setw(width) << std::setfill('0')
         << value;
}

#endif
