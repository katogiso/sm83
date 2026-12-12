package sm83_pkg;
  typedef logic [7:0]  data_t;
  typedef logic [15:0] addr_t;
  typedef struct packed {
    logic z, n, h, c;
  } flags_t;

  // The first eight values follow BASE opcode bits [5:3] for 80..BF.
  typedef enum logic [4:0] {
    ALU_ADD, ALU_ADC, ALU_SUB, ALU_SBC, ALU_AND, ALU_XOR, ALU_OR, ALU_CP,
    ALU_INC, ALU_DEC, ALU_CPL, ALU_SCF, ALU_CCF, ALU_DAA,
    ALU_RLCA, ALU_RRCA, ALU_RLA, ALU_RRA, ALU_CB
  } alu_op_t;

  typedef enum logic [2:0] {
    RLC, RRC, RL, RR, SLA, SRA, SWAP, SRL
  } shift_t;

  // Matches r[z]. The memory slot never accesses a register.
  typedef enum logic [2:0] {
    REG_B, REG_C, REG_D, REG_E, REG_H, REG_L, REG_MEM, REG_A
  } reg8_t;

  // PUSH/POP order. SP and PC have independent write ports.
  typedef enum logic [1:0] {
    PAIR_BC, PAIR_DE, PAIR_HL, PAIR_AF
  } pair_t;

  typedef enum logic [1:0] {
    WRITE_NONE, WRITE_BYTE, WRITE_PAIR
  } reg_write_t;

  typedef enum logic [4:0] {
    INS_LOCK, INS_PREFIX, INS_NOP, INS_STOP, INS_HALT, INS_DI, INS_EI,
    INS_LD, INS_LDH, INS_ALU, INS_INC16, INS_DEC16, INS_ADD16,
    INS_JR, INS_JP, INS_CALL, INS_RET, INS_RETI, INS_RST, INS_PUSH, INS_POP
  } insn_t;

  // First eight entries share the encoding of reg8_t.
  typedef enum logic [4:0] {
    OP_B, OP_C, OP_D, OP_E, OP_H, OP_L, OP_MHL, OP_A,
    OP_BC, OP_DE, OP_HL, OP_SP, OP_AF, OP_MBC, OP_MDE, OP_MHLI, OP_MHLD,
    OP_N8, OP_N16, OP_E8, OP_A16, OP_MA16, OP_MA8, OP_MC, OP_SP_E8, OP_NONE
  } operand_t;

  typedef enum logic [2:0] {
    COND_NZ, COND_Z, COND_NC, COND_C, COND_ALWAYS
  } condition_t;

  typedef enum logic [4:0] {
    M_END, M_F, M_X, M_D, M_L, M_H, M_I, M_RBC, M_WBC, M_RDE, M_WDE,
    M_RHL, M_WHL, M_RA16, M_WA16, M_RA8, M_WA8, M_RC, M_WC,
    M_WLO, M_WHI, M_SH, M_SL, M_PL, M_PH
  } m_op_t;
  typedef m_op_t [5:0] m_sequence_t; // index 0 is the BASE fetch
endpackage
