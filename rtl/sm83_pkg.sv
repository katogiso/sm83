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
endpackage
