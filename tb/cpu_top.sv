module cpu_top (
  input logic clk_i, rst_i, ce_t_i, checksum_zero_i, wake_i,
  input logic [4:0] pending_i,
  output logic [4:0] irq_ack_o,
  output logic [15:0] addr_o,
  output logic [7:0] wdata_o,
  input logic [7:0] rdata_i,
  output logic rd_o, wr_o, fetch_o, halted_o, stopped_o, locked_o, retire_o,
  output logic [15:0] af, bc, de, hl, sp, pc,
  output logic [4:0] op,
  output logic ime
);
  sm83 cpu (.*);
  assign af = cpu.af;
  assign bc = cpu.bc;
  assign de = cpu.de;
  assign hl = cpu.hl;
  assign sp = cpu.sp;
  assign pc = cpu.pc;
  assign op = cpu.op;
  assign ime = cpu.ime;
endmodule
