module dmg_video (
  input logic clk_i, rst_i, ce_t_i,
  input logic [15:0] addr_i,
  input logic [7:0] data_i,
  input logic wr_i,
  output logic [7:0] read_o
);
  logic [7:0] vram [0:8191];
  logic [7:0] oam [0:159];

  always_comb begin
    read_o = 8'hff;
    if (addr_i[15:13] == 3'b100) read_o = vram[addr_i[12:0]];
    if (addr_i >= 16'hfe00 && addr_i < 16'hfea0) read_o = oam[addr_i[7:0]];
  end
  always_ff @(posedge clk_i) if (!rst_i && ce_t_i && wr_i) begin
    if (addr_i[15:13] == 3'b100) vram[addr_i[12:0]] <= data_i;
    if (addr_i >= 16'hfe00 && addr_i < 16'hfea0) oam[addr_i[7:0]] <= data_i;
  end
endmodule
