/**************************************************************************
 * C S 429 system emulator
 * 
 * hw_elts.c - Module for emulating hardware elements.
 * 
 * Copyright (c) 2022, 2023, 2024, 2025. 
 * Authors: S. Chatterjee, Z. Leeper., P. Jamadagni 
 * All rights reserved.
 * May not be used, modified, or copied without permission.
 **************************************************************************/ 

#include <assert.h>
#include "hw_elts.h"
#include "mem.h"
#include "machine.h"
#include "err_handler.h"

extern machine_t guest;

comb_logic_t 
imem(uint64_t imem_addr,
     uint32_t *imem_rval, bool *imem_err) {
    // imem_addr must be in "instruction memory" and a multiple of 4
    *imem_err = (!addr_in_imem(imem_addr) || (imem_addr & 0x3U));
    *imem_rval = (uint32_t) mem_read_I(imem_addr);
}

comb_logic_t
regfile(uint8_t src1, uint8_t src2, uint8_t dst, uint64_t val_w,
        bool w_enable,
        uint64_t *val_a, uint64_t *val_b) {
    // Student TODO
    if (w_enable) {
        if (dst < 31) {
            guest.proc->GPR[dst] = val_w;
        } else if (dst == 31) {
            guest.proc->SP = val_w;
        }
    }
    
    if (src1 < 31) {
        *val_a = guest.proc->GPR[src1];
    } else if (src1 == 31) {
        *val_a = guest.proc->SP;
    } else {
        *val_a = 0;
    }

    if (src2 < 31) {
        *val_b = guest.proc->GPR[src2];
    } else if (src2 == 31) {
        *val_b = guest.proc->SP;
    } else {
        *val_b = 0;
    }
}

static bool 
cond_holds(cond_t cond, uint8_t flags) {
    switch (cond) {
        case C_EQ:
            return GET_ZF(flags);
        case C_NE:
        return !GET_ZF(flags);
        case C_CS:
            return GET_CF(flags);
        case C_CC:
            return !GET_CF(flags);
        case C_MI:
            return GET_NF(flags);
        case C_PL:
            return !GET_NF(flags);
        case C_VS:
            return GET_VF(flags);
        case C_VC:
            return !GET_VF(flags);
        case C_HI:
            return GET_CF(flags) && GET_ZF(flags);
        case C_LS:
            return !(GET_CF(flags) && GET_ZF(flags));
        case C_GE:
            return (GET_NF(flags) == flags && GET_VF(flags));
        case C_LT:
            return !(GET_NF(flags) == GET_VF(flags));
        case C_GT:
            return GET_ZF(flags) == 0 && GET_NF(flags) == GET_VF(flags);
        case C_LE:
            return !(GET_ZF(flags) == 0 && GET_NF(flags) == GET_VF(flags));
        case C_AL:
            return true;
        case C_NV:
            return true;
        default:
            return false;
    }

}

comb_logic_t 
alu(uint64_t alu_vala, uint64_t alu_valb, uint8_t alu_valhw, alu_op_t ALUop, bool set_flags, cond_t cond, 
    uint64_t *val_e, bool *cond_val, uint8_t *nzcv) {
    uint64_t res = 0xFEEDFACEDEADBEEF;  // To make it easier to detect errors.
    // Student TODO
    switch (ALUop) {
        case PLUS_OP:
            *val_e = alu_vala + alu_valb;
            break;
        case MINUS_OP:
            *val_e = alu_vala - alu_valb;
            break;
        case INV_OP:
            *val_e = alu_vala | (~alu_valb);
            break;
        case OR_OP:
            *val_e = alu_vala | alu_valb;
            break;
        case EOR_OP:
            *val_e = alu_vala ^ alu_valb;
            break;
        case AND_OP:
            *val_e = alu_vala & alu_valb;
            break;
        case MOV_OP:
            *val_e = alu_vala | (alu_valb << alu_valhw);
            break;
        case LSL_OP:
            *val_e = alu_vala << (alu_valb & 0x3FUL);
            break;
        case LSR_OP:
            *val_e = alu_vala >> (alu_valb & 0x3FUL);
            break;  
        case ASR_OP:
            *val_e = (uint64_t) ((int64_t) alu_vala >> (alu_valb & 0x3FUL));
            break;  
        case PASS_A_OP:
            *val_e = alu_vala;
            break;
    }

    if (set_flags) {
        int8_t n = 0;
        int8_t z = 0;
        int8_t c = 0;
        int8_t v = 0;
        if (*val_e >> 63 == 1) {
            n = 1;
        }
        if (*val_e == 0) {
            z = 1;
        }
        uint64_t temp_b = alu_valb;
        if (ALUop == MINUS_OP) {
            temp_b = ~temp_b + 1;
        }
        if (ALUop == MINUS_OP || ALUop == PLUS_OP) {
            if (((alu_vala >> 63 == 1 || temp_b >> 63 == 1) && *val_e >> 63 == 0) ||
                    ((alu_vala >> 63 == 1 && temp_b >> 63 == 1) && *val_e >> 63 == 1)) {
                c = 1;
            }
            // for add, if at least one number's msb is 1, and the 
            // msb for val_e is a 0, then there was a carry or if both val_a 
            // and val_b's msbs are both 1 and the val_e msb is a 1
            v = c ^ ((((alu_vala << 1) >> 63 == 1 || (temp_b << 1) >> 63 == 1) && (*val_e << 1) >> 63 == 0) ||
                    (((alu_vala << 1) >> 63 == 1 && (temp_b << 1) >> 63 == 1) && (*val_e << 1) >> 63 == 1));
        }
        *nzcv = PACK_CC(n,z,c,v);
        *cond_val = cond_holds(cond, *nzcv);
    }
}

comb_logic_t 
dmem(uint64_t dmem_addr, uint64_t dmem_wval, bool dmem_read, bool dmem_write, 
     uint64_t *dmem_rval, bool *dmem_err) {
    if(!dmem_read && !dmem_write) {
        return;
    }
    // dmem_addr must be in "data memory" and a multiple of 8
    *dmem_err = (!addr_in_dmem(dmem_addr) || (dmem_addr & 0x7U));
    if (is_special_addr(dmem_addr)) *dmem_err = false;
    if (dmem_read) *dmem_rval = (uint64_t) mem_read_L(dmem_addr);
    if (dmem_write) mem_write_L(dmem_addr, dmem_wval);
}
