#pragma once

#include "executor.hpp"

class ThrdExec : public Executor {
public:
  void execute_next_block() override;

protected:
  using Handler = void (ThrdExec::*)(Instr, const Instr*, const Instr*);

  void execute_clz (Instr instr, const Instr *next, const Instr *end);
  void execute_li  (Instr instr, const Instr *next, const Instr *end);
  void execute_sysc(Instr instr, const Instr *next, const Instr *end);
  void execute_st  (Instr instr, const Instr *next, const Instr *end);
  void execute_stp (Instr instr, const Instr *next, const Instr *end);
  void execute_bne (Instr instr, const Instr *next, const Instr *end);
  void execute_beq (Instr instr, const Instr *next, const Instr *end);
  void execute_selc(Instr instr, const Instr *next, const Instr *end);
  void execute_sti (Instr instr, const Instr *next, const Instr *end);
  void execute_j   (Instr instr, const Instr *next, const Instr *end);
  void execute_ssat(Instr instr, const Instr *next, const Instr *end);
  void execute_ld  (Instr instr, const Instr *next, const Instr *end);
  void execute_sbit(Instr instr, const Instr *next, const Instr *end);
  void execute_add (Instr instr, const Instr *next, const Instr *end);
  void execute_addi(Instr instr, const Instr *next, const Instr *end);

private:
  static constexpr std::array<Handler, 15> handlers {
    &ThrdExec::execute_clz,
    &ThrdExec::execute_li ,
    &ThrdExec::execute_sysc,
    &ThrdExec::execute_st,
    &ThrdExec::execute_stp,
    &ThrdExec::execute_bne,
    &ThrdExec::execute_beq,
    &ThrdExec::execute_selc,
    &ThrdExec::execute_sti,
    &ThrdExec::execute_j,
    &ThrdExec::execute_ssat,
    &ThrdExec::execute_ld,
    &ThrdExec::execute_sbit,
    &ThrdExec::execute_add,
    &ThrdExec::execute_addi
  };
};
