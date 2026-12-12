module dmg_video (
  input logic clk_i, rst_i, ce_t_i,
  input logic [15:0] addr_i,
  input logic [7:0] data_i,
  input logic wr_i,
  input logic dma_wr_i,
  input logic [7:0] dma_index_i, dma_data_i,
  input logic [12:0] dma_addr_i,
  output logic [7:0] dma_vram_o,
  output logic [7:0] read_o,
  output logic [7:0] x_o, y_o,
  output logic [1:0] shade_o,
  output logic valid_o, lcd_o, vblank_o, stat_o
);
  logic [7:0] vram [0:8191];
  logic [7:0] oam [0:159];
  logic [7:0] lcdc, scx, scy, bgp, obp0, obp1, wx, wy, lyc;
  logic [8:0] dot;
  logic [1:0] mode;
  logic [6:3] stat;
  logic stat_line, prev_stat, off;
  assign lcd_o = lcdc[7];
  assign off = !lcd_o || (wr_i && addr_i == 16'hff40 && !data_i[7]);
  assign valid_o = ce_t_i && lcd_o && y_o < 144 && dot >= 92 && dot < 252;
  assign x_o = dot[7:0] - 8'd92;
  assign vblank_o = lcd_o && y_o == 143 && dot == 455;
  assign mode = !lcd_o ? 0 : y_o >= 144 ? 1 : dot < 80 ? 2 : dot < 252 ? 3 : 0;
  assign stat_line = lcd_o && ((stat[6] && y_o == lyc) || (stat[5] && mode == 2) ||
                               (stat[4] && mode == 1) || (stat[3] && mode == 0));
  assign stat_o = stat_line && !prev_stat;

  logic [7:0] tx, ty, tile, window_line;
  logic window, window_started, window_used, wy_match;
  logic [12:0] row_addr;
  logic [1:0] bg;
  assign window = lcdc[0] && lcdc[5] && wy_match && x_o + 8'd7 >= wx;
  assign tx = window ? x_o + 8'd7 - wx : x_o + scx;
  assign ty = window ? window_line : y_o + scy;
  assign tile = vram[{2'b11,(window ? lcdc[6] : lcdc[3]),ty[7:3],tx[7:3]}];
  assign row_addr = {(!lcdc[4] && !tile[7]),tile,ty[2:0],1'b0};
  assign bg = lcdc[0] ? {vram[row_addr+13'd1][~tx[2:0]],vram[row_addr][~tx[2:0]]} : 0;
  assign window_started = valid_o && window;

  // Mode 2 selects the first ten intersecting objects in OAM order.
  typedef struct packed {
    logic [7:0] x;
    logic [3:0] attrs;
    logic [11:0] row;
  } sprite_t;
  sprite_t objects [0:9];
  logic [3:0] count;
  logic [7:0] entry, dy, tile_id;
  logic [3:0] attrs, row;
  assign entry = {dot[6:1],2'b00};
  assign dy = y_o + 8'd16 - oam[entry];
  assign attrs = oam[entry+8'd3][7:4];
  assign row = dy[3:0] ^ (attrs[2] ? 4'hf : 4'h0);
  assign tile_id = lcdc[2] ? {oam[entry+8'd2][7:1],row[3]} : oam[entry+8'd2];

  always_ff @(posedge clk_i) begin
    if (rst_i) count <= 0;
    else if (ce_t_i) begin
      if (off || dot == 455) count <= 0;
      else if (mode == 2 && dot[0] && count < 10 && dy < (lcdc[2] ? 16 : 8)) begin
        objects[count] <= {oam[entry+8'd1],attrs,tile_id,row[2:0],1'b0};
        count <= count + 1'b1;
      end
    end
  end

  // Smaller X wins. A strict comparison preserves OAM order for equal X.
  always_comb begin
    logic [7:0] best, dx;
    logic [2:0] bit_no;
    logic [1:0] color, chosen;
    logic behind, use_obp1;
    best = 255;
    chosen = 0;
    behind = 0;
    use_obp1 = 0;
    for (int i = 0; i < 10; ++i) begin
      dx = x_o + 8'd8 - objects[i].x;
      bit_no = objects[i].attrs[1] ? dx[2:0] : ~dx[2:0];
      color = {vram[{1'b0,objects[i].row}+13'd1][bit_no],
               vram[{1'b0,objects[i].row}][bit_no]};
      if (i < count && dx < 8 && color != 0 && objects[i].x < best) begin
        best = objects[i].x;
        chosen = color;
        behind = objects[i].attrs[3];
        use_obp1 = objects[i].attrs[0];
      end
    end
    shade_o = lcdc[0] ? bgp[{bg,1'b0} +: 2] : 0;
    if (lcdc[1] && chosen != 0 && (!behind || bg == 0))
      shade_o = use_obp1 ? obp1[{chosen,1'b0} +: 2] : obp0[{chosen,1'b0} +: 2];
  end

  logic vram_access, oam_access;
  assign vram_access = addr_i[15:13] == 3'b100 && mode != 3;
  assign oam_access = addr_i >= 16'hfe00 && addr_i < 16'hfea0 && !mode[1];
  assign dma_vram_o = vram[dma_addr_i];
  always_comb begin
    case (addr_i)
      16'hff40: read_o = lcdc;
      16'hff41: read_o = {1'b1,stat,y_o == lyc,mode};
      16'hff42: read_o = scy;
      16'hff43: read_o = scx;
      16'hff44: read_o = y_o;
      16'hff45: read_o = lyc;
      16'hff47: read_o = bgp;
      16'hff48: read_o = obp0;
      16'hff49: read_o = obp1;
      16'hff4a: read_o = wy;
      16'hff4b: read_o = wx;
      default: begin
        read_o = 8'hff;
        if (vram_access) read_o = vram[addr_i[12:0]];
        if (oam_access) read_o = oam[addr_i[7:0]];
      end
    endcase
  end
  always_ff @(posedge clk_i) begin
    if (rst_i) begin
      lcdc <= 8'h91;
      bgp <= 8'hfc;
      obp0 <= 255;
      obp1 <= 255;
      scx <= 0;
      scy <= 0;
      wx <= 0;
      wy <= 0;
      lyc <= 0;
      stat <= 0;
      prev_stat <= 0;
      dot <= 0;
      y_o <= 0;
      window_line <= 0;
      window_used <= 0;
      wy_match <= 0;
    end else if (ce_t_i) begin
      prev_stat <= stat_line;
      if (off || (dot == 455 && y_o == 153)) begin
        dot <= 0;
        y_o <= 0;
        window_line <= 0;
        window_used <= 0;
        wy_match <= 0;
      end else if (dot == 455) begin
        dot <= 0;
        y_o <= y_o + 1'b1;
        if (window_used) window_line <= window_line + 1'b1;
        window_used <= 0;
      end else begin
        dot <= dot + 1'b1;
        if (dot == 0 && y_o == wy) wy_match <= 1;
        if (window_started) window_used <= 1;
      end
      if (dma_wr_i) oam[dma_index_i] <= dma_data_i;
      if (wr_i) begin
        case (addr_i)
          16'hff40: lcdc <= data_i;
          16'hff41: stat <= data_i[6:3];
          16'hff42: scy <= data_i;
          16'hff43: scx <= data_i;
          16'hff45: lyc <= data_i;
          16'hff47: bgp <= data_i;
          16'hff48: obp0 <= data_i;
          16'hff49: obp1 <= data_i;
          16'hff4a: wy <= data_i;
          16'hff4b: wx <= data_i;
          default: ;
        endcase
        if (vram_access) vram[addr_i[12:0]] <= data_i;
        if (oam_access) oam[addr_i[7:0]] <= data_i;
      end
    end
  end
endmodule
