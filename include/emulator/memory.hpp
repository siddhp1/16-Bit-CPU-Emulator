#ifndef MEMORY_HPP
#define MEMORY_HPP

#include <array>
#include <cstdint>
#include <iostream>
#include <vector>

#include "config.hpp"

constexpr size_t MEM_SIZE = 65536;

class Memory {
 private:
  std::array<uint8_t, MEM_SIZE> memory;

 public:
  [[nodiscard]] uint8_t ReadByte(const uint16_t addr) const noexcept;
  [[nodiscard]] uint16_t ReadWord(const uint16_t addr) const noexcept;
  void WriteByte(const uint16_t addr, const uint8_t val) noexcept;
  void WriteWord(const uint16_t addr, const uint16_t val) noexcept;

  friend std::ostream& operator<<(std::ostream& os, const Memory& mem);
};

#endif
