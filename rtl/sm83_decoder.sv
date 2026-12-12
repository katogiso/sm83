module sm83_decoder import sm83_pkg::*; (
  input  data_t opcode_i,
  input  logic cb_page_i, z_i, c_i,
  output insn_t insn_o,
  output operand_t first_o, second_o, // operands in assembly order
  output alu_op_t alu_o,
  output logic [7:3] cb_o,
  output data_t vector_o,
  output condition_t condition_o,
  output logic taken_o, flags_we_o, can_retire_o,
  output logic [1:0] bytes_o,
  output logic [2:0] cycles_o,
  output m_sequence_t sequence_o
);
  logic [2:0] y, z;
  operand_t ry, rz, rr, stack_pair;
  assign y = opcode_i[5:3];
  assign z = opcode_i[2:0];
  assign ry = operand_t'({2'b00, y});
  assign rz = operand_t'({2'b00, z});
  assign rr = operand_t'({3'b010, y[2:1]});
  assign stack_pair = rr == OP_SP ? OP_AF : rr;
  assign cb_o = opcode_i[7:3];
  assign vector_o = opcode_i & 8'h38;

  // F is included even when decoding the second byte of a CB instruction.
  function automatic m_sequence_t path(
    input m_op_t m2 = M_END, m3 = M_END, m4 = M_END, m5 = M_END, m6 = M_END
  );
    return {m6, m5, m4, m3, m2, M_F};
  endfunction

  always_comb begin
    condition_o = COND_ALWAYS;
    if (!cb_page_i) begin
      casez (opcode_i)
        8'b001??000, 8'b110??000, 8'b110??010, 8'b110??100:
          condition_o = condition_t'({1'b0, y[1:0]});
        default: ;
      endcase
    end
    case (condition_o)
      COND_NZ: taken_o = !z_i;
      COND_Z:  taken_o = z_i;
      COND_NC: taken_o = !c_i;
      COND_C:  taken_o = c_i;
      default: taken_o = 1'b1;
    endcase
  end

  always_comb begin
    insn_o = INS_LOCK;
    first_o = OP_NONE;
    second_o = OP_NONE;
    alu_o = ALU_ADD;
    bytes_o = 1;
    sequence_o = path();

    if (cb_page_i) begin
      insn_o = INS_ALU;
      alu_o = ALU_CB;
      first_o = rz;
      bytes_o = 2;
      sequence_o = path(M_X);
      if (rz == OP_MHL)
        sequence_o = path(M_X, M_RHL, opcode_i[7:6] == 1 ? M_END : M_WHL);
    end else case (opcode_i[7:6])
      2'd0: case (z)
        0: case (y)
          0: insn_o = INS_NOP;
          1: begin
            insn_o = INS_LD;
            first_o = OP_MA16;
            second_o = OP_SP;
            bytes_o = 3;
            sequence_o = path(M_L, M_H, M_WLO, M_WHI);
          end
          2: begin
            insn_o = INS_STOP;
            bytes_o = 2; // padding byte skipped without a bus read
          end
          default: begin
            insn_o = INS_JR;
            first_o = OP_E8;
            bytes_o = 2;
            sequence_o = path(M_D, taken_o ? M_I : M_END);
          end
        endcase
        1: if (y[0]) begin
          insn_o = INS_ADD16;
          first_o = OP_HL;
          second_o = rr;
          sequence_o = path(M_I);
        end else begin
          insn_o = INS_LD;
          first_o = rr;
          second_o = OP_N16;
          bytes_o = 3;
          sequence_o = path(M_L, M_H);
        end
        2: begin
          insn_o = INS_LD;
          first_o = y[0] ? OP_A : operand_t'(OP_MBC + 5'(y[2:1]));
          second_o = y[0] ? operand_t'(OP_MBC + 5'(y[2:1])) : OP_A;
          case (y[2:1])
            0: sequence_o = path(y[0] ? M_RBC : M_WBC);
            1: sequence_o = path(y[0] ? M_RDE : M_WDE);
            default: sequence_o = path(y[0] ? M_RHL : M_WHL);
          endcase
        end
        3: begin
          insn_o = y[0] ? INS_DEC16 : INS_INC16;
          first_o = rr;
          sequence_o = path(M_I);
        end
        4, 5: begin
          insn_o = INS_ALU;
          alu_o = z[0] ? ALU_DEC : ALU_INC;
          first_o = ry;
          if (ry == OP_MHL) sequence_o = path(M_RHL, M_WHL);
        end
        6: begin
          insn_o = INS_LD;
          first_o = ry;
          second_o = OP_N8;
          bytes_o = 2;
          sequence_o = path(M_D, ry == OP_MHL ? M_WHL : M_END);
        end
        7: begin
          insn_o = INS_ALU;
          first_o = OP_A;
          case (y)
            0: alu_o = ALU_RLCA;
            1: alu_o = ALU_RRCA;
            2: alu_o = ALU_RLA;
            3: alu_o = ALU_RRA;
            4: alu_o = ALU_DAA;
            5: alu_o = ALU_CPL;
            6: alu_o = ALU_SCF;
            7: alu_o = ALU_CCF;
          endcase
        end
      endcase
      2'd1: if (opcode_i == 8'h76) insn_o = INS_HALT;
      else begin
        insn_o = INS_LD;
        first_o = ry;
        second_o = rz;
        if (ry == OP_MHL) sequence_o = path(M_WHL);
        if (rz == OP_MHL) sequence_o = path(M_RHL);
      end
      2'd2: begin
        insn_o = INS_ALU;
        alu_o = alu_op_t'({2'b00, y});
        first_o = OP_A;
        second_o = rz;
        if (rz == OP_MHL) sequence_o = path(M_RHL);
      end
      2'd3: casez (opcode_i)
        8'b110??000: begin
          insn_o = INS_RET;
          sequence_o = taken_o ? path(M_I, M_PL, M_PH, M_I) : path(M_I);
        end
        8'hc9, 8'hd9: begin
          insn_o = opcode_i[4] ? INS_RETI : INS_RET;
          sequence_o = path(M_PL, M_PH, M_I);
        end
        8'b11??0001, 8'b11??0101: begin
          insn_o = z[2] ? INS_PUSH : INS_POP;
          first_o = stack_pair;
          sequence_o = z[2] ? path(M_I, M_SH, M_SL) : path(M_PL, M_PH);
        end
        8'b110??010, 8'hc3, 8'b110??100, 8'hcd: begin
          insn_o = z[2] ? INS_CALL : INS_JP;
          first_o = OP_A16;
          bytes_o = 3;
          if (!taken_o) sequence_o = path(M_L, M_H);
          else if (z[2]) sequence_o = path(M_L, M_H, M_I, M_SH, M_SL);
          else sequence_o = path(M_L, M_H, M_I);
        end
        8'b11???110: begin
          insn_o = INS_ALU;
          alu_o = alu_op_t'({2'b00, y});
          first_o = OP_A;
          second_o = OP_N8;
          bytes_o = 2;
          sequence_o = path(M_D);
        end
        8'b11???111: begin
          insn_o = INS_RST;
          sequence_o = path(M_I, M_SH, M_SL);
        end
        8'hcb: insn_o = INS_PREFIX;
        8'he0, 8'hf0, 8'he2, 8'hf2, 8'hea, 8'hfa: begin
          insn_o = y[0] ? INS_LD : INS_LDH;
          first_o = OP_A;
          second_o = OP_A;
          if (y[0]) begin
            bytes_o = 3;
            sequence_o = path(M_L, M_H, y[1] ? M_RA16 : M_WA16);
            if (y[1]) second_o = OP_MA16;
            else first_o = OP_MA16;
          end else if (z[1]) begin
            sequence_o = path(y[1] ? M_RC : M_WC);
            if (y[1]) second_o = OP_MC;
            else first_o = OP_MC;
          end else begin
            bytes_o = 2;
            sequence_o = path(M_D, y[1] ? M_RA8 : M_WA8);
            if (y[1]) second_o = OP_MA8;
            else first_o = OP_MA8;
          end
        end
        8'he8, 8'hf8: begin
          insn_o = y[1] ? INS_LD : INS_ADD16;
          first_o = y[1] ? OP_HL : OP_SP;
          second_o = y[1] ? OP_SP_E8 : OP_E8;
          bytes_o = 2;
          sequence_o = path(M_D, M_I, y[1] ? M_END : M_I);
        end
        8'he9: begin
          insn_o = INS_JP;
          first_o = OP_HL;
        end
        8'hf9: begin
          insn_o = INS_LD;
          first_o = OP_SP;
          second_o = OP_HL;
          sequence_o = path(M_I);
        end
        8'hf3: insn_o = INS_DI;
        8'hfb: insn_o = INS_EI;
        default: insn_o = INS_LOCK;
      endcase
    endcase
  end

  always_comb begin
    can_retire_o = insn_o != INS_LOCK && insn_o != INS_PREFIX;
    flags_we_o = (insn_o == INS_ALU && (!cb_page_i || !opcode_i[7])) ||
                 insn_o == INS_ADD16 || second_o == OP_SP_E8 ||
                 (insn_o == INS_POP && first_o == OP_AF);
    cycles_o = 1;
    for (int i = 1; i < 6; i++)
      if (sequence_o[i] != M_END) cycles_o = 3'(i + 1);
  end
endmodule
