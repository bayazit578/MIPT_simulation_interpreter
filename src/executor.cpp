#include "executor.hpp"


#define INCR_PC cpu_->set_pc(cpu_->get_pc() + sizeof(Word))

#define IS_CTRL(instr)     \
    (instr.instr == kJ     \
  || instr.instr == kBne   \
  || instr.instr == kBeq   \
  || instr.instr == kSysc  \
  || instr.instr == kSt    \
  || instr.instr == kStp   \
  || instr.instr == kSti)
 

Register CoreState::get_reg(std::size_t spec) {
  check_range(spec);
  return gpr_regs[spec];
}

Register CoreState::get_pc() {
  return pc;
}

std::size_t CoreState::reg_offset(std::size_t index) {
  if (index >= kNumRegs) {
    throw std::runtime_error("cpu: invalid register");
  }

  return static_cast<std::size_t>(
    offsetof(CoreState, gpr_regs) + index * sizeof(Register)
  );
}

std::size_t CoreState::pc_offset() {
  return static_cast<std::size_t>(
    offsetof(CoreState, pc)
  );
}

void CoreState::set_reg(std::size_t spec, Register val) {
  check_range(spec);

  gpr_regs[spec] = val;
}

void CoreState::set_pc(Register val) {
  pc = val;
}

void CoreState::check_range(std::size_t spec) {
  if (spec < 0 || spec >= kNumRegs) {
    throw std::out_of_range("cpu: register is out of range");
  }
}


Executor::BasicBlock Executor::decode_next_block() {
  BasicBlock block;
  Register   address = pc();

  while (true) {
    Instr instr = decoder(fetch_instr(address));
    block.push_back(instr);

    address += sizeof(Word);

    if (IS_CTRL(instr)) {
      return block;
    }
  }
}

void Executor::apply_pending_writes() {
  for (const WriteEvent &write : pending_writes_) {
    const std::size_t write_end = write.addr + write.size;

    for (auto it = cache_.begin(); it != cache_.end();) {
      const std::size_t block_start = it->first;
      const std::size_t block_end   =
        block_start + it->second.size() * sizeof(Word);

      if (write.addr < block_end && block_start < write_end) {

        IF_DEBUG(
          std::cerr << "[smc]: invalidate block PC=" << block_start
                    << " size=" << block_end - block_start << '\n';
        )

        it = cache_.erase(it);
      } else
        it++;
    }
  }

  pending_writes_.clear();
}
