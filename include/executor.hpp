#pragma once

#include <cstdint>
#include <array>
#include <cstddef>
#include <vector>
#include <unordered_map>
#include <iostream>

#include "memory.hpp"
#include "isa.hpp"

using Register = std::uint32_t;


#ifdef DEBUG
#define IF_DEBUG(...) __VA_ARGS__
#else
#define IF_DEBUG(...)
#endif


struct CoreState {
public:
  CoreState()
    : gpr_regs{}, pc{0}
  {
  };

  ~CoreState() = default;

  Register get_reg(std::size_t spec);
  Register get_pc ();
  void     set_reg(std::size_t spec, Register val);
  void     set_pc (Register val);

  static std::size_t reg_offset(std::size_t index);
  static std::size_t pc_offset ();

private:
  Register gpr_regs[kNumRegs];
  Register pc;

  void check_range(std::size_t spec);
};


class Executor {
public:
  Executor()
    : memory_{}
  {
    cpu_ = new CoreState{};
  }

  virtual ~Executor() {
    delete cpu_;
  }

  Executor(const Executor&) = delete;
  Executor& operator=(const Executor&) = delete;

  using BasicBlock = std::vector<Instr>;

  virtual void reset();
  virtual void execute_next_block() = 0;
  BasicBlock   decode_next_block();
  
  Register pc() {
    return cpu_->get_pc();
  }

  Register reg(std::size_t spec) {
    return cpu_->get_reg(spec);
  }

  void set_syscall_result(Register value) {
    cpu_->set_reg(0, value);
  }

  void  load_instrs(std::vector<Word> &instrs);
  Word  fetch_instr(size_t address);
  Instr decoder    (Word inst_code);

  struct Syscall {
    Register num;
    std::array<Register, kSyscArgNum> args;
  };

  Byte* guest_ptr(std::size_t addr, std::size_t count) {
    return memory_.ptr(addr, count);
  }

protected:
  std::unordered_map<Register, BasicBlock> cache_;

  struct WriteEvent {
    std::size_t addr;
    std::size_t size;
  };

  std::vector<WriteEvent> pending_writes_;


  void record_write(std::size_t addr, std::size_t size) {
    pending_writes_.push_back({addr, size});
  }

  void apply_pending_writes();


  CoreState *cpu_;
  Memory    memory_;

private:
  std::size_t program_bytes_ = 0;
};
