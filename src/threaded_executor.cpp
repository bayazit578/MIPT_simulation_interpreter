#include "threaded_executor.hpp"

#include "bit_ops.hpp"


#if defined(__clang__)
#define THRD_MUSTTAIL [[clang::musttail]]
#elif defined(__GNUC__)
#define THRD_MUSTTAIL [[gnu::musttail]]
#else
#define THRD_MUSTTAIL
#endif

#define INCR_PC cpu_->set_pc(cpu_->get_pc() + sizeof(Word))


void ThrdExec::execute_clz(Instr instr, const Instr* next, const Instr* end) {
  std::uint32_t value = cpu_->get_reg(instr.field2);
  std::uint32_t mask  = 1 << (kWordSize - 1);
  std::uint32_t i     = 0;

  for (; i < kWordSize && (value & mask) == 0; i++) {
    value <<= 1;
  }

  cpu_->set_reg(instr.field1, i);

  INCR_PC;
  if (next == end) {
    return;
  }
  THRD_MUSTTAIL return (this->*handlers[next->instr])(*next, next + 1, end);
}

void ThrdExec::execute_li(Instr instr, const Instr* next, const Instr* end) {
  std::uint32_t bit_width = FIELD3_WIDTH(instr.instr);
  SignedWord    extd_imm  = sgn_extend(instr.field3, bit_width);
  cpu_->set_reg(instr.field1, (Register)extd_imm);

  INCR_PC;
  if (next == end) {
    return;
  }
  THRD_MUSTTAIL return (this->*handlers[next->instr])(*next, next + 1, end);
}

void ThrdExec::execute_sysc(Instr instr, const Instr* next, const Instr* end) {
  Syscall sysc;
  sysc.num = cpu_->get_reg(kSyscNumReg);

  for (std::uint8_t i = 0; i < kSyscArgNum; i++) {
    sysc.args[i] = cpu_->get_reg(i);
  }

  INCR_PC;
  throw sysc;
}

void ThrdExec::execute_st(Instr instr, const Instr* next, const Instr* end) {
  std::uint32_t bit_width = FIELD3_WIDTH(instr.instr);
  SignedWord    extd_imm  = sgn_extend  (instr.field3, bit_width);

  std::size_t addr = cpu_->get_reg(instr.field1) + extd_imm;
  memory_.store<Word>(addr, cpu_->get_reg(instr.field2));
  record_write(addr, sizeof(Word));

  INCR_PC;
  if (next == end) {
    return;
  }
  THRD_MUSTTAIL return (this->*handlers[next->instr])(*next, next + 1, end);
}

void ThrdExec::execute_stp(Instr instr, const Instr* next, const Instr* end) {
  std::uint32_t field4_mask = get_mask(FIELD4_WIDTH(instr.instr));
  Word          field4      = (instr.field3 >> FIELD3_WIDTH(instr.instr))
                            & field4_mask;

  std::uint32_t field3_mask = get_mask(FIELD3_WIDTH(instr.instr));
  Word          field3      = instr.field3 & field3_mask;

  std::uint32_t bit_width = FIELD4_WIDTH(instr.instr);
  SignedWord    extd_imm  = sgn_extend  (field4, bit_width);

  std::size_t addr = cpu_->get_reg(instr.field1) + extd_imm;
  memory_.store<Word>(addr    , cpu_->get_reg(instr.field2));
  record_write(addr, sizeof(Word));
  memory_.store<Word>(addr + 4, cpu_->get_reg(field3));
  record_write(addr + 4, sizeof(Word));

  INCR_PC;
  if (next == end) {
    return;
  }
  THRD_MUSTTAIL return (this->*handlers[next->instr])(*next, next + 1, end);
}

void ThrdExec::execute_bne(Instr instr, const Instr* next, const Instr* end) {
  std::uint32_t bit_width   = FIELD3_WIDTH(instr.instr);
  SignedWord    extd_offset = sgn_extend  (instr.field3, bit_width);
  Word          target      = extd_offset << 2;

  bool cond = cpu_->get_reg(instr.field1) != cpu_->get_reg(instr.field2);

  Word pc_prev = cpu_->get_pc();
  cpu_->set_pc(cond ? pc_prev + sizeof(Word) + target
                   : pc_prev + sizeof(Word));
  if (next == end) {
    return;
  }
  THRD_MUSTTAIL return (this->*handlers[next->instr])(*next, next + 1, end);
}

void ThrdExec::execute_beq(Instr instr, const Instr* next, const Instr* end) {
  std::uint32_t bit_width   = FIELD3_WIDTH(instr.instr);
  SignedWord    extd_offset = sgn_extend  (instr.field3, bit_width);
  Word          target      = extd_offset << 2;

  bool cond = cpu_->get_reg(instr.field1) == cpu_->get_reg(instr.field2);

  Word pc_prev = cpu_->get_pc();
  cpu_->set_pc(cond ? pc_prev + sizeof(Word) + target
                   : pc_prev + sizeof(Word));
  if (next == end) {
    return;
  }
  THRD_MUSTTAIL return (this->*handlers[next->instr])(*next, next + 1, end);
}

void ThrdExec::execute_selc(Instr instr, const Instr* next, const Instr* end) {
  Register rs1  = reg(instr.field2);
  Register rs2  = reg(instr.field3);
  bool     cond = rs1 > rs2;

  Register result = cond ? rs1 : rs2;
  cpu_->set_reg(instr.field1, result);

  INCR_PC;
  if (next == end) {
    return;
  }
  THRD_MUSTTAIL return (this->*handlers[next->instr])(*next, next + 1, end);
}

void ThrdExec::execute_sti(Instr instr, const Instr* next, const Instr* end) {
  std::uint32_t bit_width   = FIELD3_WIDTH(instr.instr);
  SignedWord    extd_offset = sgn_extend  (instr.field3, bit_width);

  std::size_t addr = reg(instr.field1) + extd_offset;
  memory_.store(addr, reg(instr.field2));
  record_write(addr, sizeof(Word));
  cpu_->set_reg(instr.field1, addr);

  INCR_PC;
  if (next == end) {
    return;
  }
  THRD_MUSTTAIL return (this->*handlers[next->instr])(*next, next + 1, end);
}

void ThrdExec::execute_j(Instr instr, const Instr* next, const Instr* end) {
  Register current_pc = pc();
  cpu_->set_pc((current_pc & 0xF0000000) | (instr.field3 << 2));
  if (next == end) {
    return;
  }
  THRD_MUSTTAIL return (this->*handlers[next->instr])(*next, next + 1, end);
}

void ThrdExec::execute_ssat(Instr instr, const Instr* next, const Instr* end) {
  Register ssatred = sgn_sat(cpu_->get_reg(instr.field1), instr.field3);
  cpu_->set_reg(instr.field1, ssatred);

  INCR_PC;
  if (next == end) {
    return;
  }
  THRD_MUSTTAIL return (this->*handlers[next->instr])(*next, next + 1, end);
}

void ThrdExec::execute_ld(Instr instr, const Instr* next, const Instr* end) {
  std::uint32_t bit_width   = FIELD3_WIDTH(instr.instr);
  SignedWord    extd_offset = sgn_extend  (instr.field3, bit_width);

  std::size_t addr = cpu_->get_reg(instr.field1) + extd_offset;
  Word        val  = memory_.load<Word>(addr);
  cpu_->set_reg(instr.field2, val);

  INCR_PC;
  if (next == end) {
    return;
  }
  THRD_MUSTTAIL return (this->*handlers[next->instr])(*next, next + 1, end);
}

void ThrdExec::execute_sbit(Instr instr, const Instr* next, const Instr* end) {
  Register sbit = 1 << instr.field3;
  cpu_->set_reg(instr.field1, sbit);

  INCR_PC;
  if (next == end) {
    return;
  }
  THRD_MUSTTAIL return (this->*handlers[next->instr])(*next, next + 1, end);
}

void ThrdExec::execute_add(Instr instr, const Instr* next, const Instr* end) {
  Register sum = cpu_->get_reg(instr.field2) + cpu_->get_reg(instr.field3);
  cpu_->set_reg(instr.field1, sum);

  INCR_PC;
  if (next == end) {
    return;
  }

  THRD_MUSTTAIL return (this->*handlers[next->instr])(*next, next + 1, end);
}

void ThrdExec::execute_addi(Instr instr, const Instr* next, const Instr* end) {
  const std::uint32_t bit_width = FIELD3_WIDTH(instr.instr);
  const SignedWord immediate = sgn_extend(instr.field3, bit_width);
  Register sum = cpu_->get_reg(instr.field1) + immediate;
  cpu_->set_reg(instr.field2, sum);

  INCR_PC;
  if (next == end) {
    return;
  }

  THRD_MUSTTAIL return (this->*handlers[next->instr])(*next, next + 1, end);
}

void Executor::reset() {
  *cpu_          = CoreState{};
  memory_        = Memory{};
  program_bytes_ = 0;
  pending_writes_.clear();
}

void Executor::load_instrs(std::vector<Word> &instrs) {
  memory_.load_instrs(0, instrs);
  program_bytes_ = instrs.size() * sizeof(Word);
}

Word Executor::fetch_instr(size_t address) {
  if (address % sizeof(Word) != 0 || address > program_bytes_
      || sizeof(Word) > program_bytes_ - address) {
    throw std::out_of_range("cpu: instruction address is out of range");
  }
  return memory_.load<Word>(address);
}

Instr Executor::decoder(Word instr_code) {
  Instr instr{};
  GET_OPCODE(instr_code, instr);

  switch(instr.opc) {
    case Opcode::opClz  : GET_ALL_FIELDS(kClz );
    case Opcode::opLi   : GET_ALL_FIELDS(kLi  );
    case Opcode::opSysc : GET_ALL_FIELDS(kSysc);
    case Opcode::opSt   : GET_ALL_FIELDS(kSt  );
    case Opcode::opStp  : GET_ALL_FIELDS(kStp );
    case Opcode::opBne  : GET_ALL_FIELDS(kBne );
    case Opcode::opBeq  : GET_ALL_FIELDS(kBeq );
    case Opcode::opSelc : GET_ALL_FIELDS(kSelc);
    case Opcode::opSti  : GET_ALL_FIELDS(kSti );
    case Opcode::opJ    : GET_ALL_FIELDS(kJ   );
    case Opcode::opSsat : GET_ALL_FIELDS(kSsat);
    case Opcode::opLd   : GET_ALL_FIELDS(kLd  );
    case Opcode::opSbit : GET_ALL_FIELDS(kSbit);
    case Opcode::opAdd  : GET_ALL_FIELDS(kAdd );
    case Opcode::opAddi : GET_ALL_FIELDS(kAddi);
  }

  return instr;
}

void ThrdExec::execute_next_block() {
  Register start = pc();
  auto     found = cache_.find(start);

  if (found == cache_.end()) {
    found = cache_.emplace(start, decode_next_block()).first;
  }

  const BasicBlock& block = found->second;
  const Instr*      first = block.data();
  const Instr*      end   = first + block.size();

  (this->*handlers[first->instr])(*first, first + 1, end);

  apply_pending_writes();
}
