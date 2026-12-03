#include "base_executor.hpp"

#include "bit_ops.hpp"


#define INCR_PC cpu_->set_pc(cpu_->get_pc() + sizeof(Word))


void BtCdExec::execute_next_block() {
  Register start = pc();
  auto     found = cache_.find(start);

  if (found == cache_.end()) {
    found = cache_.emplace(start, decode_next_block()).first;
  }

  for (const Instr &instr : found->second) {
    executor(instr);
  }

  apply_pending_writes();
}

void BtCdExec::reset() {
  Executor::reset();
  cache_.clear();
}

void BtCdExec::executor(Instr instr) {
  switch(instr.instr) {
    case kClz:
      execute_clz(instr);
      break;
    case kLi:
      execute_li(instr);
      break;
    case kSysc:
      execute_sysc(instr);
      break;
    case kSt:
      execute_st(instr);
      break;
    case kStp:
      execute_stp(instr);
      break;
    case kBne:
      execute_bne(instr);
      break;
    case kBeq:
      execute_beq(instr);
      break;
    case kSelc:
      execute_selc(instr);
      break;
    case kSti:
      execute_sti(instr);
      break;
    case kJ:
      execute_j(instr);
      break;
    case kSsat:
      execute_ssat(instr);
      break;
    case kLd:
      execute_ld(instr);
      break;
    case kSbit: 
      execute_sbit(instr);
      break;
    case kAdd: 
      execute_add(instr);
      break;
    case kAddi: 
      execute_addi(instr);
      break;
  }
}

void BtCdExec::execute_clz(Instr instr) {
  std::uint32_t value = cpu_->get_reg(instr.field2);
  std::uint32_t mask  = 1 << (kWordSize - 1);
  std::uint32_t i     = 0;

  for (; i < kWordSize && (value & mask) == 0; i++) {
    value <<= 1;
  }

  cpu_->set_reg(instr.field1, i);

  INCR_PC;
}

void BtCdExec::execute_li(Instr instr) {
  std::uint32_t bit_width = FIELD3_WIDTH(instr.instr);
  SignedWord    extd_imm  = sgn_extend(instr.field3, bit_width);
  cpu_->set_reg(instr.field1, (Register)extd_imm);

  INCR_PC;
}

void BtCdExec::execute_sysc(Instr instr) {
  Syscall sysc;
  sysc.num = cpu_->get_reg(kSyscNumReg);

  for (std::uint8_t i = 0; i < kSyscArgNum; i++) {
    sysc.args[i] = cpu_->get_reg(i);
  }

  INCR_PC;
  throw sysc;
}

void BtCdExec::execute_st(Instr instr) {
  std::uint32_t bit_width = FIELD3_WIDTH(instr.instr);
  SignedWord    extd_imm  = sgn_extend  (instr.field3, bit_width);

  std::size_t addr = cpu_->get_reg(instr.field1) + extd_imm;
  memory_.store<Word>(addr, cpu_->get_reg(instr.field2));
  record_write(addr, sizeof(Word));

  INCR_PC;
}

void BtCdExec::execute_stp(Instr instr) {
  std::uint32_t field4_mask = get_mask(FIELD4_WIDTH(instr.instr));
  Word          field4      = (instr.field3 >> FIELD3_WIDTH(instr.instr)) 
                            & field4_mask;

  std::uint32_t field3_mask = get_mask(FIELD3_WIDTH(instr.instr));
  Word          field3      = instr.field3 & field3_mask;

  std::uint32_t bit_width = FIELD4_WIDTH(instr.instr);
  Word          extd_imm  = sgn_extend  (field4, bit_width);

  std::size_t addr = cpu_->get_reg(instr.field1) + extd_imm;
  memory_.store<Word>(addr    , cpu_->get_reg(instr.field2));
  record_write(addr, sizeof(Word));
  memory_.store<Word>(addr + 4, cpu_->get_reg(field3));
  record_write(addr + 4, sizeof(Word));

  INCR_PC;
}

void BtCdExec::execute_bne(Instr instr) {
  std::uint32_t bit_width   = FIELD3_WIDTH(instr.instr);
  SignedWord    extd_offset = sgn_extend  (instr.field3, bit_width);
  Word          target      = extd_offset << 2;

  bool cond = cpu_->get_reg(instr.field1) != cpu_->get_reg(instr.field2);

  Word pc_prev = cpu_->get_pc();
  cpu_->set_pc(cond ? pc_prev + sizeof(Word) + target
                    : pc_prev + sizeof(Word));
}

void BtCdExec::execute_beq(Instr instr) {
  std::uint32_t bit_width   = FIELD3_WIDTH(instr.instr);
  SignedWord    extd_offset = sgn_extend  (instr.field3, bit_width);
  Word          target      = extd_offset << 2;

  bool cond = cpu_->get_reg(instr.field1) == cpu_->get_reg(instr.field2);

  Word pc_prev = cpu_->get_pc();
  cpu_->set_pc(cond ? pc_prev + sizeof(Word) + target
                    : pc_prev + sizeof(Word));
}

void BtCdExec::execute_selc(Instr instr) {
  Register rs1  = reg(instr.field2);
  Register rs2  = reg(instr.field3);
  bool     cond = rs1 > rs2;

  Register result = cond ? rs1 : rs2;
  cpu_->set_reg(instr.field1, result);

  INCR_PC;
}

void BtCdExec::execute_sti(Instr instr) {
  std::uint32_t bit_width   = FIELD3_WIDTH(instr.instr);
  SignedWord    extd_offset = sgn_extend  (instr.field3, bit_width);

  std::size_t addr = reg(instr.field1) + extd_offset;
  memory_.store(addr, reg(instr.field2));
  record_write(addr, sizeof(Word));
  cpu_->set_reg(instr.field1, addr);

  INCR_PC;
}

void BtCdExec::execute_j(Instr instr) {
  Register current_pc = pc();
  cpu_->set_pc((current_pc & 0xF0000000) | (instr.field3 << 2));
}

void BtCdExec::execute_ssat(Instr instr) {
  Register ssatred = sgn_sat(cpu_->get_reg(instr.field1), instr.field3);
  cpu_->set_reg(instr.field1, ssatred);

  INCR_PC;
}

void BtCdExec::execute_ld(Instr instr) {
  std::uint32_t bit_width   = FIELD3_WIDTH(instr.instr);
  SignedWord    extd_offset = sgn_extend  (instr.field3, bit_width);

  std::size_t addr = cpu_->get_reg(instr.field1) + extd_offset;
  Word        val  = memory_.load<Word>(addr);
  cpu_->set_reg(instr.field2, val);

  INCR_PC;
}

void BtCdExec::execute_sbit(Instr instr) {
  Register sbit = 1 << instr.field3;
  cpu_->set_reg(instr.field1, sbit);

  INCR_PC;
}

void BtCdExec::execute_add(Instr instr) {
  Register sum = cpu_->get_reg(instr.field2) + cpu_->get_reg(instr.field3);
  cpu_->set_reg(instr.field1, sum);

  INCR_PC;
}

void BtCdExec::execute_addi(Instr instr) {
  const std::uint32_t bit_width = FIELD3_WIDTH(instr.instr);
  const SignedWord immediate = sgn_extend(instr.field3, bit_width);
  Register sum = cpu_->get_reg(instr.field1) + immediate;
  cpu_->set_reg(instr.field2, sum);

  INCR_PC;
}
