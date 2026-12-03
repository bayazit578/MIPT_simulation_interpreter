#pragma once

#include "executor.hpp"

class BtCdExec : public Executor {
public:
  void reset() override;
  void execute_next_block() override;

protected:
  void executor (Instr instr);

private:
  void execute_clz (Instr instr);
  void execute_li  (Instr instr);
  void execute_sysc(Instr instr);
  void execute_st  (Instr instr);
  void execute_stp (Instr instr);
  void execute_bne (Instr instr);
  void execute_beq (Instr instr);
  void execute_selc(Instr instr);
  void execute_sti (Instr instr);
  void execute_j   (Instr instr);
  void execute_ssat(Instr instr);
  void execute_ld  (Instr instr);
  void execute_sbit(Instr instr);
  void execute_add (Instr instr);
  void execute_addi(Instr instr);
};
