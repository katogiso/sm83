module dmg_video (
  input logic clk_i, rst_i, ce_t_i,
  input logic [15:0] addr_i,
  input logic [7:0] data_i,
  input logic wr_i,
  output logic [7:0] read_o,
  output logic [7:0] x_o, y_o,
  output logic [1:0] shade_o,
  output logic valid_o, lcd_o, vblank_o
);
  logic [7:0] vram [0:8191];
  logic [7:0] oam [0:159];
  logic [7:0] lcdc, scx, scy, bgp;
  logic [8:0] dot;
  logic [7:0] tx, ty, tile;
  logic [12:0] row_addr;
  logic [1:0] bg;
  assign lcd_o = lcdc[7];
  assign valid_o = ce_t_i && lcd_o && y_o < 144 && dot >= 92 && dot < 252;
  assign x_o = dot[7:0] - 8'd92;
  assign vblank_o = lcd_o && y_o == 143 && dot == 455;

  assign tx = x_o + scx;
  assign ty = y_o + scy;
  assign tile = vram[{2'b11,lcdc[3],ty[7:3],tx[7:3]}];
  assign row_addr = {(!lcdc[4] && !tile[7]),tile,ty[2:0],1'b0};
  assign bg = lcdc[0] ? {vram[row_addr+13'd1][~tx[2:0]],vram[row_addr][~tx[2:0]]} : 0;
  assign shade_o = bgp[{bg,1'b0} +: 2];

  always_comb begin
    case (addr_i)
      16'hff40: read_o = lcdc;
      16'hff42: read_o = scy;
      16'hff43: read_o = scx;
      16'hff44: read_o = y_o;
      16'hff47: read_o = bgp;
      default: begin
        read_o = 8'hff;
        if (addr_i[15:13] == 3'b100) read_o = vram[addr_i[12:0]];
        if (addr_i >= 16'hfe00 && addr_i < 16'hfea0) read_o = oam[addr_i[7:0]];
      end
    endcase
  end
  always_ff @(posedge clk_i) begin
    if (rst_i) begin
      lcdc <= 8'h91;
      bgp <= 8'hfc;
      scx <= 0;
      scy <= 0;
      dot <= 0;
      y_o <= 0;
    end else if (ce_t_i) begin
      if (!lcd_o || (wr_i && addr_i == 16'hff40 && !data_i[7])) begin
        dot <= 0;
        y_o <= 0;
      end else if (dot == 455) begin
        dot <= 0;
        y_o <= y_o == 153 ? 0 : y_o + 1'b1;
      end else dot <= dot + 1'b1;
      if (wr_i) begin
        case (addr_i)
          16'hff40: lcdc <= data_i;
          16'hff42: scy <= data_i;
          16'hff43: scx <= data_i;
          16'hff47: bgp <= data_i;
          default: ;
        endcase
        if (addr_i[15:13] == 3'b100) vram[addr_i[12:0]] <= data_i;
        if (addr_i >= 16'hfe00 && addr_i < 16'hfea0) oam[addr_i[7:0]] <= data_i;
      end
    end
  end
endmodule
