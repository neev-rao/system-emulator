/**************************************************************************
 * C S 429 system emulator
 *
 * instr_Fetch.c - Fetch stage of instruction processing pipeline.
 **************************************************************************/

#include "hw_elts.h"
#include "instr.h"
#include "instr_pipeline.h"
#include "machine.h"
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

extern machine_t guest;
extern mem_status_t dmem_status;

/*
 * Select PC logic.
 * STUDENT TO-DO:
 * Write the next PC to *current_PC.
 */

static comb_logic_t
select_PC(uint64_t pred_PC,                  // The predicted PC
          opcode_t D_opcode, uint64_t val_a, // Possible correction from RET
          uint64_t D_seq_succ,               // this is only used in CBZ/CBNZ EC
          opcode_t M_opcode, bool M_cond_val, // b.cond correction
          uint64_t seq_succ, // Possible correction from B.cond
          uint64_t *current_PC) {
  /*
   * Students: Please leave this code
   * at the top of this function.
   * You may modify below it.
   */
  if (D_opcode == OP_RET && val_a == RET_FROM_MAIN_ADDR) {
    *current_PC = 0; // PC can't be 0 normally.
    return;
  }
  // Modify starting here.
  // Student TODO
  
  if (M_opcode == OP_B_COND && !M_cond_val) {
    *current_PC = seq_succ;
  } else if (D_opcode == OP_RET) {
    *current_PC = val_a;
  } else {
    *current_PC = pred_PC;
  }

}

/*
 * Predict PC logic. Conditional branches are predicted taken.
 * STUDENT TO-DO:
 * Write the predicted next PC to *predicted_PC
 * and the next sequential pc to *seq_succ.
 */

static comb_logic_t predict_PC(uint64_t current_PC, uint32_t insnbits,
                               opcode_t op, uint64_t *predicted_PC,
                               uint64_t *seq_succ) {
  /*
   * Students: Please leave this code
   * at the top of this function.
   * You may modify below it.
   */
  if (!current_PC) {
    return; // We use this to generate a halt instruction.
  }
  // Modify starting here.
  // Student TODO
  *seq_succ = current_PC + 4;
  opcode_t cmd = itable[bitfield_u32(insnbits, 21, 11)]; 

  // unconditional branch
  if (cmd == OP_B) {
    *predicted_PC = current_PC + bitfield_s64(insnbits, 0, 26);
  } else if (cmd == OP_B_COND) {
    *predicted_PC = current_PC + bitfield_s64(insnbits, 5, 19);
  } else if (cmd == OP_BL) {
    *predicted_PC = current_PC + bitfield_s64(insnbits, 0, 26);
  } else if (cmd == OP_RET) {
    *predicted_PC = guest.proc->GPR[bitfield_u32(insnbits, 5, 5)];
  } else {
    *predicted_PC = *seq_succ;
  }
  
  
}

/*
 * Helper function to recognize the aliased instructions:
 * LSL, LSR, CMP, CMN, and TST. We do this only to simplify the
 * implementations of the shift operations (rather than having
 * to implement UBFM in full).
 * STUDENT TO-DO
 */

static void fix_instr_aliases(uint32_t insnbits, opcode_t *op) {
  // Student TODO
  if (*op == OP_UBFM) {
    if (((insnbits >> 10) & 63) == 63) {
      // ubfm -> lsr
      *op = OP_LSR;
    } else {
      // ubfm -> lsl
      *op = OP_LSL;
    }

  } else if (*op == OP_CMP_RR) {
    // cmp -> subs
    *op = OP_SUBS_RR;
  } else if (*op == OP_CMN_RR) {
    // cmn -> adds
    *op = OP_ADDS_RR;

  } else if (*op == OP_TST_RR) {
    // test -> ands
    *op = OP_ANDS_RR;
  }
}

/*
 * Fetch stage logic.
 * STUDENT TO-DO:
 * Implement the fetch stage.
 *
 * Use in as the input pipeline register,
 * and update the out pipeline register as output.
 * Additionally, update PC for the next
 * cycle's predicted PC.
 *
 * You will also need the following helper functions:
 * select_pc, predict_pc, and imem.
 */

comb_logic_t fetch_instr(f_instr_impl_t *in, d_instr_impl_t *out) {
  bool imem_err = 0;
  uint64_t current_PC = guest.proc->PC;
  // Student TODO: Comment this line back in and fill in parameters
 // set guest -> PC maybe??
  uint32_t insnbits = 0;
  imem(current_PC, &insnbits, &imem_err);

  uint64_t *seq_succ;
  opcode_t op = itable[bitfield_u32(insnbits, 21, 11)]; 
  fix_instr_aliases(insnbits, &op);


  predict_PC(current_PC, insnbits, op, &(in->pred_PC), seq_succ);
  
  select_PC(in->pred_PC, D_in->op, X_in->val_a, X_in->seq_succ_PC, M_in->op, M_in->cond_holds,
              *seq_succ, &current_PC);

  guest.proc->PC = current_PC;
  /*
   * Students: This case is for generating HLT instructions
   * to stop the pipeline. Only write your code in the **else** case.
   */
  if (!current_PC || F_in->status == STAT_HLT) {
    out->insnbits = 0xD4400000U;
    out->op = OP_HLT;
    out->print_op = OP_HLT;
    imem_err = false;
  } else {
    out->insnbits = insnbits;
    out->op = op;
    out->print_op = op;
    if (op == OP_ADRP) {
      out->multipurpose_val.adrp_val = current_PC;
    } else {
      out->multipurpose_val.seq_succ_PC = *seq_succ;
    }
  }

  if (imem_err || out->op == OP_ERROR) {
    in->status = STAT_INS;
    F_in->status = in->status;
  } else if (out->op == OP_HLT) {
    in->status = STAT_HLT;
    F_in->status = in->status;
  } else {
    in->status = STAT_AOK;
  }
  out->status = in->status;

  return;
}
