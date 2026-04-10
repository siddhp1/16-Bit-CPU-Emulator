#include "emulator/memory.hpp"

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>

#include "emulator/helpers.hpp"

// NOLINTBEGIN(cppcoreguidelines-pro-bounds-constant-array-index,cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)

uint8_t Memory::ReadByte(const uint16_t addr) const noexcept {
  return memory[addr];
}

uint16_t Memory::ReadWord(const uint16_t addr) const noexcept {
  // NOLINTNEXTLINE(hicpp-signed-bitwise)
  return memory[addr] | memory[addr + 1U] << 8U;
}

void Memory::WriteByte(const uint16_t addr, const uint8_t val) noexcept {
  memory[addr] = val;
}

void Memory::WriteWord(const uint16_t addr, const uint16_t val) noexcept {
  memory[addr] = val & 0xFFU;
  // NOLINTNEXTLINE(hicpp-signed-bitwise)
  memory[addr + 1] = val >> 8U & 0xFFU;
}

// NOLINTEND(cppcoreguidelines-pro-bounds-constant-array-index,cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)

// Outputs memory in 256-byte blocks
std::ostream& operator<<(std::ostream& os, const Memory& mem) {
  const std::size_t matrix_rows = 16;
  const std::size_t matrix_cols = 16;
  const std::size_t total_width = (matrix_cols * 3) + 1;
  const std::size_t blocks = 256;
  const std::size_t block_size = 256;

  for (std::size_t block = 0; block < blocks; ++block) {
    // Top border with block number centered
    const std::string block_header =
        " Addresses " + std::to_string(block * block_size) + " - " +
        std::to_string((block * block_size) + block_size - 1) + " ";
    std::string border_line = "+";
    const std::size_t dashes_total = (total_width > block_header.size())
                                         ? total_width - block_header.size()
                                         : 0;
    const std::size_t left_dashes = dashes_total / 2;
    const std::size_t right_dashes = dashes_total - left_dashes;
    border_line.append(std::string(left_dashes, '-'));
    border_line.append(block_header);
    border_line.append(std::string(right_dashes, '-'));
    border_line.append("+\n");
    os << border_line;

    for (std::size_t row = 0; row < matrix_rows; ++row) {
      os << "| ";
      for (std::size_t col = 0; col < matrix_cols; ++col) {
        auto addr = static_cast<uint8_t>((row * matrix_cols) + col);
        // NOLINTBEGIN(cppcoreguidelines-pro-bounds-constant-array-index)
        insert_hex(os,
                   static_cast<int>(mem.memory[(block * block_size) + addr]), 2,
                   false);
        // NOLINTEND(cppcoreguidelines-pro-bounds-constant-array-index)
        if (col < matrix_cols - 1) {
          os << " ";
        }
      }
      os << " |\n";
    }

    // Bottom border
    os << "+";
    for (std::size_t x = 0; x < total_width; ++x) {
      os << "-";
    }
    os << "+\n";

    // Spacing for following blocks
    if (block < blocks - 1) {
      os << "\n";
    }
  }

  return os;
}
