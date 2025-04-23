/**************************************************************************
 * C S 429 system emulator
 *
 * Bubble and stall checking logic.
 * STUDENT TO-DO:
 * Implement logic for hazard handling.
 *
 * handle_hazards is called from proc.c with the appropriate
 * parameters already set, you must implement the logic for it.
 *
 * You may optionally use the other three helper functions to
 * make it easier to follow your logic.
 **************************************************************************/

#include "hazard_control.h"
#include "machine.h"

extern machine_t guest;
extern mem_status_t dmem_status;
 
/* Use this method to actually bubble/stall a pipeline stage.
 * Call it in handle_hazards(). Do not modify this code. */
void pipe_control_stage(proc_stage_t stage, bool bubble, bool stall) {
  pipe_reg_t *pipe;
  switch (stage) {
  case S_FETCH:
    pipe = F_instr;
    break;
  case S_DECODE:
    pipe = D_instr;
    break;
  case S_EXECUTE:
    pipe = X_instr;
    break;
  case S_MEMORY:
    pipe = M_instr;
    break;
  case S_WBACK:
    pipe = W_instr;
    break;
  default:
    printf("Error: incorrect stage provided to pipe control.\n");
    return;
  }
  if (bubble && stall) {
    printf("Error: cannot bubble and stall at the same time.\n");
    pipe->ctl = P_ERROR;
  }
  // If we were previously in an error state, stay there.
  if (pipe->ctl == P_ERROR)
    return;

  if (bubble) {
    pipe->ctl = P_BUBBLE;
  } else if (stall) {
    pipe->ctl = P_STALL;
  } else {
    pipe->ctl = P_LOAD;
  }
}
 
bool check_ret_hazard(opcode_t D_opcode) {
  return D_opcode == OP_RET;
}
 
 #ifdef EC
bool check_br_hazard(opcode_t D_opcode) {
  return false;
}
 
bool check_cb_hazard(opcode_t D_opcode, uint64_t D_val_a) {
  return false;
}
 #endif
 
bool check_mispred_branch_hazard(opcode_t X_opcode, bool X_condval) {
  // Student TODO
  return (X_opcode == OP_B_COND && !X_condval);
}
 
bool check_load_use_hazard(opcode_t D_opcode, uint8_t D_src1, uint8_t D_src2,
                            opcode_t X_opcode, uint8_t X_dst) {
  // Student TODO
  return X_opcode == OP_LDUR && ((X_dst == D_src1) || (X_dst == D_src2));
}
 
bool error(stat_t status) {
  return status != STAT_AOK && status != STAT_BUB;
}
 
comb_logic_t handle_hazards(opcode_t D_opcode, uint8_t D_src1, uint8_t D_src2,
                             uint64_t D_val_a, opcode_t X_opcode, uint8_t X_dst,
                             bool X_condval) {
  /* Students: Change this code */
  // This will need to be updated in week 3, good enough for week 1-2
#ifdef PIPE
  //Student TODO WEEK 3

  // make sure this is actually squashing, bubbling, or stalling properly
  bool retHazard = check_ret_hazard(D_opcode);
  bool loadHazard = check_load_use_hazard(D_opcode, D_src1, D_src2, X_opcode, X_dst);
  bool branchHazard = check_mispred_branch_hazard(X_opcode, X_condval);

  bool mError = error(M_out->status);
  bool wError = error(W_out->status);
  bool dError = error(D_out->status);
  bool dMemStall = dmem_status == IN_FLIGHT;

  if (retHazard || loadHazard || branchHazard || dMemStall || mError || wError || dError) {
    if(dMemStall) {
      pipe_control_stage(S_FETCH, false, true);
      pipe_control_stage(S_DECODE, false, true);
      pipe_control_stage(S_EXECUTE, false, true);
      pipe_control_stage(S_MEMORY, false, true);
      pipe_control_stage(S_WBACK, false, true);
    } else if (branchHazard) {
      pipe_control_stage(S_FETCH, false, false);
  
      pipe_control_stage(S_DECODE, true, false);
      pipe_control_stage(S_EXECUTE, true, false);
  
      pipe_control_stage(S_MEMORY, false, false);
      pipe_control_stage(S_WBACK, false, false);
  
    }
    else if (loadHazard) {
      pipe_control_stage(S_FETCH, false, true);
      pipe_control_stage(S_DECODE, false, true);
      pipe_control_stage(S_EXECUTE, true, false);
      
      pipe_control_stage(S_MEMORY, false, false);
      pipe_control_stage(S_WBACK, false, false);
    }
    else if(retHazard) {
      pipe_control_stage(S_FETCH, false, true);
      pipe_control_stage(S_DECODE, true, false);
      
      pipe_control_stage(S_EXECUTE, false, false);
      pipe_control_stage(S_MEMORY, false, false);
      pipe_control_stage(S_WBACK, false, false);
    }
    if(dError) {
      pipe_control_stage(S_FETCH, false, true);
      pipe_control_stage(S_DECODE, false, true);
      pipe_control_stage(S_EXECUTE, false, false);
      pipe_control_stage(S_MEMORY, false, false);
      pipe_control_stage(S_WBACK, false, false);
    } else if (mError) {
      X_in->X_sigs.set_flags = false;
      pipe_control_stage(S_FETCH, false, false);
      pipe_control_stage(S_DECODE, false, false);
      pipe_control_stage(S_EXECUTE, false, false);
      
      pipe_control_stage(S_MEMORY, true, false);
      
      pipe_control_stage(S_WBACK, false, false);
    } else if (wError) {
      pipe_control_stage(S_FETCH, false, true);
      pipe_control_stage(S_DECODE, false, true);
      pipe_control_stage(S_EXECUTE, false, true);
      pipe_control_stage(S_MEMORY, false, true);
  
      pipe_control_stage(S_WBACK, false, false);
    }
  } else {
    pipe_control_stage(S_FETCH, false, false);
    pipe_control_stage(S_DECODE, false, false);
    pipe_control_stage(S_EXECUTE, false, false);
    pipe_control_stage(S_MEMORY, false, false);
    pipe_control_stage(S_WBACK, false, false);  
  }
  

#else
  pipe_control_stage(S_FETCH, false, false);
  pipe_control_stage(S_DECODE, false, false);
  pipe_control_stage(S_EXECUTE, false, false);
  pipe_control_stage(S_MEMORY, false, false);
  pipe_control_stage(S_WBACK, false, false);                         
#endif
}