#ifndef CPU_HPP
#define CPU_HPP

#include <array>
#include <cstdint>
#include <optional>

#include "instruction.hpp"
#include "memory.hpp"

class Cpu {
 private:
  std::array<uint16_t, 8> gpr;  // 8 16-bit general-purpose registers
  bool halted;
  uint16_t ir;  // 16-bit instruction register
  uint16_t pc;  // 16-bit program counter
  uint16_t next_pc;

  [[nodiscard]] uint16_t ReadRegister(const RegisterId id) const noexcept;
  void WriteRegister(const RegisterId id, const uint16_t value) noexcept;

 public:
  Cpu() : gpr{}, ir{0}, pc{0}, next_pc{0}, halted{false} {}
  // State constructor for unit testing
  Cpu(std::array<uint16_t, 8> gpr, uint16_t ir, uint16_t pc, bool halted)
      : gpr{gpr}, ir{ir}, pc{pc}, next_pc{static_cast<uint16_t>(pc + 2U)}, halted{halted} {}

  [[nodiscard]] Instruction Decode() const noexcept;
  void Execute(const Instruction& ins, Memory& memory) noexcept;
  void Fetch(const Memory& memory) noexcept;
  bool GetHalted() const noexcept;
  [[nodiscard]] uint16_t GetIr() const noexcept;
  [[nodiscard]] uint16_t GetPc() const noexcept;
  [[nodiscard]] uint16_t GetRegister(RegisterId id) const noexcept;

  [[nodiscard]] static uint16_t SignExtend(
      const uint16_t imm, const Opcode opcode, const std::optional<AluFunct> alu_funct) noexcept;
};

std::ostream& operator<<(std::ostream& os, const Cpu& cpu);

#endif
