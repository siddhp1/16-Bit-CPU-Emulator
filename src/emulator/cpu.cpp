#include "emulator/cpu.hpp"

#include <algorithm>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <variant>
#include <vector>

#include "emulator/helpers.hpp"
#include "emulator/instruction.hpp"
#include "emulator/memory.hpp"

// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers,hicpp-signed-bitwise,readability-magic-numbers)

uint16_t Cpu::ReadRegister(const RegisterId id) const noexcept {
  // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-constant-array-index)
  return gpr[static_cast<std::size_t>(id)];
}

void Cpu::WriteRegister(const RegisterId id, const uint16_t value) noexcept {
  // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-constant-array-index)
  gpr[static_cast<std::size_t>(id)] = value;
}

Instruction Cpu::Decode() const noexcept {
  Instruction ins{.raw = ir};

  const uint8_t opcode_bits = ir & 0b111U;
  ins.opcode = static_cast<Opcode>(opcode_bits);

  switch (ins.opcode) {
    case Opcode::R_TYPE:
      ins.dest = static_cast<RegisterId>((ir >> 3U) & 0b111U);
      ins.src1 = static_cast<RegisterId>((ir >> 6U) & 0b111U);
      ins.src2 = static_cast<RegisterId>((ir >> 9U) & 0b111U);
      ins.funct = static_cast<AluFunct>((ir >> 12U) & 0xFU);
      break;
    case Opcode::I_TYPE:
      ins.src1 = static_cast<RegisterId>((ir >> 3U) & 0b111U);
      ins.funct = static_cast<AluFunct>((ir >> 6U) & 0b111);
      ins.imm = SignExtend((ir >> 9) & 0x7FU, ins.opcode,
                           std::get<AluFunct>(ins.funct));  // imm7
      break;
    case Opcode::L_TYPE:
    case Opcode::JALR:
      ins.dest = static_cast<RegisterId>((ir >> 3U) & 0b111U);
      ins.src1 = static_cast<RegisterId>((ir >> 6U) & 0b111U);
      ins.imm =
          SignExtend((ir >> 9) & 0x7FU, ins.opcode, std::nullopt);  // imm7
      break;
    case Opcode::S_TYPE:
      ins.src2 = static_cast<RegisterId>((ir >> 3U) & 0b111U);
      ins.src1 = static_cast<RegisterId>((ir >> 6U) & 0b111U);
      ins.imm =
          SignExtend((ir >> 9) & 0x7FU, ins.opcode, std::nullopt);  // imm7
      break;
    case Opcode::B_TYPE:
      ins.src1 = static_cast<RegisterId>((ir >> 3U) & 0b111U);
      ins.funct = static_cast<BranchFunct>((ir >> 6U) & 0b11);
      ins.imm =
          SignExtend((ir >> 8) & 0xFFU, ins.opcode, std::nullopt);  // imm8
      break;
    case Opcode::JAL:
      ins.dest = static_cast<RegisterId>((ir >> 3U) & 0b111U);
      ins.imm = SignExtend((ir >> 6) & 0x3FFU, ins.opcode, std::nullopt);
      break;
    case Opcode::LUI:
      ins.dest = static_cast<RegisterId>((ir >> 3U) & 0b111U);
      ins.imm = (ir >> 6) & 0x3FFU;
      break;
  }
  return ins;
}

void Cpu::Execute(const Instruction& ins, Memory& memory) noexcept {
  switch (ins.opcode) {
    case Opcode::R_TYPE:
    case Opcode::I_TYPE: {
      const auto* src1 = std::get_if<RegisterId>(&ins.src1);
      const auto* funct = std::get_if<AluFunct>(&ins.funct);
      if (src1 == nullptr || funct == nullptr) {
        break;
      }

      const uint16_t x = ReadRegister(*src1);

      uint16_t y = 0;
      if (ins.opcode == Opcode::R_TYPE) {
        const auto* src2 = std::get_if<RegisterId>(&ins.src2);
        const auto* dest = std::get_if<RegisterId>(&ins.dest);
        if (src2 == nullptr || dest == nullptr) {
          break;
        }
        y = ReadRegister(*src2);
      } else {
        y = static_cast<int16_t>(ins.imm);
      }

      uint16_t result = 0;
      switch (*funct) {
        case AluFunct::AND:
          result = x & y;
          break;
        case AluFunct::OR:
          result = x | y;
          break;
        case AluFunct::XOR:
          result = x ^ y;
          break;
        case AluFunct::SLL:
          result = x << (y & 0xFU);
          break;
        case AluFunct::SRL:
          result = x >> (y & 0xFU);
          break;
        case AluFunct::SRA:
          result = static_cast<uint16_t>(static_cast<int16_t>(x) >> (y & 0xFU));
          break;
        case AluFunct::SLT:
          result = static_cast<int16_t>(x) < static_cast<int16_t>(y) ? 1U : 0U;
          break;
        case AluFunct::ADD:
          result = x + y;
          break;
        case AluFunct::SUB:
          result = x - y;
          break;
        case AluFunct::ECALL:
          halted = true;
          break;
      }

      if (ins.opcode == Opcode::R_TYPE) {
        WriteRegister(std::get<RegisterId>(ins.dest), result);
      } else {
        WriteRegister(*src1, result);
      }
      break;
    }
    case Opcode::L_TYPE: {
      const auto* dest = std::get_if<RegisterId>(&ins.dest);
      const auto* src1 = std::get_if<RegisterId>(&ins.src1);
      if (dest == nullptr || src1 == nullptr) {
        break;
      }

      // const auto addr = static_cast<uint16_t>(
      // ReadRegister(*src1) + SignExtend(ins.imm, ins.opcode, std::nullopt));
      const auto addr = static_cast<uint16_t>(ReadRegister(*src1) + ins.imm);
      WriteRegister(*dest, memory.ReadWord(addr));
      break;
    }
    case Opcode::S_TYPE: {
      const auto* value_reg = std::get_if<RegisterId>(&ins.src2);
      const auto* src1 = std::get_if<RegisterId>(&ins.src1);
      if (value_reg == nullptr || src1 == nullptr) {
        break;
      }

      // const auto addr = static_cast<uint16_t>(
      // ReadRegister(*src1) + SignExtend(ins.imm, ins.opcode, std::nullopt));
      const auto addr = static_cast<uint16_t>(ReadRegister(*src1) + ins.imm);
      memory.WriteWord(addr, ReadRegister(*value_reg));
      break;
    }
    case Opcode::B_TYPE: {
      const auto* src1 = std::get_if<RegisterId>(&ins.src1);
      if (src1 == nullptr) {
        break;
      }

      BranchFunct branch_funct = BranchFunct::BEQZ;
      if (const auto* bf = std::get_if<BranchFunct>(&ins.funct)) {
        branch_funct = *bf;
      } else if (const auto* af = std::get_if<AluFunct>(&ins.funct)) {
        branch_funct =
            static_cast<BranchFunct>(static_cast<uint8_t>(*af) & 0b11U);
      } else {
        break;
      }

      const auto x = static_cast<int16_t>(ReadRegister(*src1));
      bool execute_branch = false;
      switch (branch_funct) {
        case BranchFunct::BEQZ:
          execute_branch = x == 0;
          break;
        case BranchFunct::BNEZ:
          execute_branch = x != 0;
          break;
        case BranchFunct::BLTZ:
          execute_branch = x < 0;
          break;
        case BranchFunct::BGEZ:
          execute_branch = x >= 0;
          break;
      }

      if (execute_branch) {
        pc = static_cast<uint16_t>(pc + ins.imm);
      }
      break;
    }
    case Opcode::JAL: {
      const auto* dest = std::get_if<RegisterId>(&ins.dest);
      if (dest == nullptr) {
        break;
      }

      WriteRegister(*dest, pc);
      pc = static_cast<uint16_t>(pc + ins.imm);
      break;
    }
    case Opcode::JALR: {
      const auto* dest = std::get_if<RegisterId>(&ins.dest);
      const auto* src1 = std::get_if<RegisterId>(&ins.src1);
      if (dest == nullptr || src1 == nullptr) {
        break;
      }

      const uint16_t next_pc = pc;
      pc = static_cast<uint16_t>(ReadRegister(*src1) + ins.imm);

      WriteRegister(*dest, next_pc);
      break;
    }
    case Opcode::LUI: {
      const auto* dest = std::get_if<RegisterId>(&ins.dest);
      if (dest == nullptr) {
        break;
      }

      WriteRegister(*dest, static_cast<uint16_t>(ins.imm << 6U));
      break;
    }
  }
}

void Cpu::Fetch(const Memory& memory) noexcept {
  const uint8_t low = memory.ReadByte(pc++);
  const uint8_t high = memory.ReadByte(pc++);
  ir = (high << 8U) | low;

  // Prevent loop-around
  if (pc == 0) {
    halted = true;
    return;
  }
}

bool Cpu::GetHalted() const noexcept { return halted; }

uint16_t Cpu::GetIr() const noexcept { return ir; }

uint16_t Cpu::GetPc() const noexcept { return pc; }

uint16_t Cpu::GetRegister(RegisterId id) const noexcept {
  return ReadRegister(id);
}

uint16_t Cpu::SignExtend(const uint16_t imm, const Opcode opcode,
                        const std::optional<AluFunct> alu_funct) noexcept {
  switch (opcode) {
    case Opcode::I_TYPE:
      if (alu_funct.has_value()) {
        switch (*alu_funct) {
          case AluFunct::SLL:
          case AluFunct::SRL:
          case AluFunct::SRA:
            return imm;
          default:
            break;
        }
      }
      [[fallthrough]];
    case Opcode::L_TYPE:
    case Opcode::S_TYPE:
    case Opcode::JALR:
      return (imm & 0x40U) != 0U ? (imm | ~0x7FU) : imm;
    case Opcode::B_TYPE:
      return (imm & 0x80U) != 0U ? (imm | ~0xFFU) : imm;
    case Opcode::JAL:
      return (imm & 0x200U) != 0U ? (imm | ~0x3FFU) : imm;
    default:
      return 0U;  // Should never reach
  }
}

std::ostream& operator<<(std::ostream& os, const Cpu& cpu) {
  std::vector<std::string> lines;

  {
    std::ostringstream oss;
    for (uint8_t i = 0; i <= static_cast<uint8_t>(RegisterId::x7); ++i) {
      const auto reg = static_cast<RegisterId>(i);
      oss << reg << ": ";
      insert_hex(oss, cpu.GetRegister(reg), 4, true);
      oss << (i != static_cast<uint8_t>(RegisterId::x7) ? " " : "");
    }
    lines.push_back(oss.str());
  }

  {
    std::ostringstream oss;
    oss << "PC: " << static_cast<int>(cpu.GetPc());
    lines.push_back(oss.str());
  }

  {
    std::ostringstream oss;
    oss << "IR: " << std::bitset<16>(cpu.GetIr());
    lines.push_back(oss.str());
  }

  // Calculate the maximum line length
  std::size_t max_length = 0;
  for (const auto& line : lines) {
    max_length = std::max(line.size(), max_length);
  }

  // Top border
  os << "+" << std::string(max_length + 2, '-') << "+\n";

  // CPU state content
  for (const auto& line : lines) {
    os << "| " << line << std::string(max_length - line.size(), ' ') << " |\n";
  }

  // Bottom border
  os << "+" << std::string(max_length + 2, '-') << "+";

  return os;
}

// NOLINTEND(cppcoreguidelines-avoid-magic-numbers,hicpp-signed-bitwise,readability-magic-numbers)
