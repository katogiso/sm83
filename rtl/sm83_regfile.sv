module sm83_regfile import sm83_pkg::*; #(
  parameter bit SKIP_BOOT = 1
) (
  input  logic clk_i, rst_i, ce_t_i, checksum_zero_i,
  input  reg8_t read_sel_i,
  output data_t read_data_o,

  input  reg_write_t write_i,
  input  reg8_t byte_sel_i,
  input  pair_t pair_sel_i,
  input  addr_t data_i,         // low byte for WRITE_BYTE
  input  logic hl_step_i, hl_dec_i,
  input  logic flags_we_i, sp_we_i, pc_we_i,
  input  flags_t flags_i,
  input  addr_t sp_i, pc_i,

  output addr_t af_o, bc_o, de_o, hl_o, sp_o, pc_o
);
  data_t a;
  flags_t f;
  assign af_o = {a, f, 4'b0};

  always_comb begin
    case (read_sel_i)
      REG_B:   read_data_o = bc_o[15:8];
      REG_C:   read_data_o = bc_o[7:0];
      REG_D:   read_data_o = de_o[15:8];
      REG_E:   read_data_o = de_o[7:0];
      REG_H:   read_data_o = hl_o[15:8];
      REG_L:   read_data_o = hl_o[7:0];
      REG_MEM: read_data_o = '0;
      REG_A:   read_data_o = a;
    endcase
  end

  always_ff @(posedge clk_i) begin
    if (rst_i) begin
      a    <= SKIP_BOOT ? 8'h01 : '0;
      f    <= SKIP_BOOT ? (checksum_zero_i ? 4'h8 : 4'hb) : '0;
      bc_o <= SKIP_BOOT ? 16'h0013 : '0;
      de_o <= SKIP_BOOT ? 16'h00d8 : '0;
      hl_o <= SKIP_BOOT ? 16'h014d : '0;
      sp_o <= SKIP_BOOT ? 16'hfffe : '0;
      pc_o <= SKIP_BOOT ? 16'h0100 : '0;
    end else if (ce_t_i) begin
      if (pc_we_i) pc_o <= pc_i;
      if (sp_we_i) sp_o <= sp_i;
      if (flags_we_i) f <= flags_i;

      if (hl_step_i) hl_o <= hl_dec_i ? hl_o - 16'd1 : hl_o + 16'd1;
      case (write_i)
        WRITE_BYTE: case (byte_sel_i)
          REG_B: bc_o[15:8] <= data_i[7:0];
          REG_C: bc_o[7:0]  <= data_i[7:0];
          REG_D: de_o[15:8] <= data_i[7:0];
          REG_E: de_o[7:0]  <= data_i[7:0];
          REG_H: hl_o[15:8] <= data_i[7:0];
          REG_L: hl_o[7:0]  <= data_i[7:0];
          REG_MEM: ;
          REG_A: a <= data_i[7:0];
        endcase
        WRITE_PAIR: case (pair_sel_i)
          PAIR_BC: bc_o <= data_i;
          PAIR_DE: de_o <= data_i;
          PAIR_HL: hl_o <= data_i;
          PAIR_AF: begin
            a <= data_i[15:8];
            f <= data_i[7:4]; // POP AF takes priority over flags_we_i
          end
        endcase
        default: ;
      endcase
    end
  end
endmodule
