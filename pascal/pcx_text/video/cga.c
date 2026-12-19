/* CGA 4-colour and 2-colour rasterizer callbacks. */

static void ufont_cb_cga4(GlyphContext UFONT_FAR* ctx)
{
  TFontObject UFONT_FAR* font = font_object_at(ctx->font_data);
  uint16_t fg = (uint16_t)((uint16_t)U.color_table[ctx->fg_word & 3] << 8) | (uint16_t)U.color_table[ctx->fg_word & 3];
  uint16_t bg = (uint16_t)((uint16_t)U.color_table[ctx->bg_word & 3] << 8) | (uint16_t)U.color_table[ctx->bg_word & 3];
  uint16_t flags = ctx->flags;
  uint16_t style = ctx->style;
  uint16_t width_bits = ctx->width_bits;
  uint16_t x = ctx->x;
  uint16_t y = ctx->y;
  uint16_t height_offset = ctx->height_offset;
  uint16_t row_add;
  uint16_t dx, ax, bx, cx;
  uint16_t si, di;
  uint16_t shift_mask, byte_count, rows, row_skip;
  uint16_t row_di, row_si;
  uint8_t sh, mask;
  FarPtr video = make_far(ctx->drv->video_seg, 0);
  FarPtr src = make_far(font->header.bitmap_seg, 0);
  uint16_t i;

  dx = (uint16_t)(x >> 2);
  ax = (uint16_t)(y >> 1);
  ax = (uint16_t)(ax << 4);
  dx = (uint16_t)(dx + ax);
  ax = (uint16_t)(ax << 2);
  dx = (uint16_t)(dx + ax);
  row_add = 0x2000;
  if (y & 1)
  {
    dx = (uint16_t)(dx + 0x2000);
    row_add = 0xE050;
  }
  mask = (uint8_t)(0xFFu << (uint8_t)((((7 ^ (uint8_t)(width_bits << 1)) + 1) & 7)));
  sh = (uint8_t)((x << 1) & 7);
  shift_mask = (uint16_t)(((uint16_t)mask << 8) | sh);
  byte_count = ufont_ceil8(width_bits);
  rows = font->header.row_count;
  row_skip = (uint16_t)(font->header.row_stride - byte_count);
  di = dx;
  si = ctx->bitmap_ofs;
  cx = shift_mask;

  if (style == 0)
  {
    if (cx == 0xFF00)
    {
      uint16_t r = rows;
      do
      {
        row_di = di;
        cx = byte_count;
        do
        {
          dx = ufont_expand2(mem_rd8(src, si));
          si++;
          if (flags & 0x20)
          {
            ax = dx;
            dx = (uint16_t)~dx;
            mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) & dx));
            ax &= fg;
            ax = ufont_swap16(ax);
            mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) | ax));
          }
          else
          {
            ax = (uint16_t)((dx & fg) | ((uint16_t)~dx & bg));
            ax = ufont_swap16(ax);
            mem_wr16(video, di, ax);
          }
          di = (uint16_t)(di + 2);
        }
        while (--cx);
        di = (uint16_t)(row_di + row_add);
        row_add ^= 0xC050;
        si = (uint16_t)(si + row_skip);
      }
      while (--r);
    }
    else
    {
      uint16_t r = rows;
      bx = byte_count;
      do
      {
        row_di = di;
        row_si = si;
        for (i = 0; i < bx; i++)
        {
          dx = ufont_expand2(mem_rd8(src, si));
          if (flags & 0x20)
          {
            ax = (uint16_t)(dx >> 8);
            ax = (uint16_t)~ufont_ror16(ax, sh);
            mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) & ax));
            ax = (uint16_t)(dx & 0xFF);
            ax = (uint16_t)~ufont_ror16(ax, sh);
            mem_wr16(video, (uint16_t)(di + 1), (uint16_t)(mem_rd16(video, (uint16_t)(di + 1)) & ax));
            dx &= fg;
            ax = (uint16_t)(dx >> 8);
            ax = ufont_ror16(ax, sh);
            mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) | ax));
            ax = (uint16_t)(dx & 0xFF);
            ax = ufont_ror16(ax, sh);
            mem_wr16(video, (uint16_t)(di + 1), (uint16_t)(mem_rd16(video, (uint16_t)(di + 1)) | ax));
          }
          else
          {
            ax = ufont_ror16(0xFF00, sh);
            mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) & ax));
            mem_wr16(video, (uint16_t)(di + 1), (uint16_t)(mem_rd16(video, (uint16_t)(di + 1)) & ax));
            dx = (uint16_t)((dx & fg) | ((uint16_t)~dx & bg));
            ax = (uint16_t)(dx >> 8);
            ax = ufont_ror16(ax, sh);
            mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) | ax));
            ax = (uint16_t)(dx & 0xFF);
            ax = ufont_ror16(ax, sh);
            mem_wr16(video, (uint16_t)(di + 1), (uint16_t)(mem_rd16(video, (uint16_t)(di + 1)) | ax));
          }
          si++;
          di = (uint16_t)(di + 2);
        }
        di = (uint16_t)(row_di + row_add);
        row_add ^= 0xC050;
        si = (uint16_t)(row_si + bx + row_skip);
      }
      while (--r);
    }
  }
  else if (style == 3 || style == 1)
  {
    uint16_t r = rows;
    bx = byte_count;
    do
    {
      row_di = di;
      row_si = si;
      for (i = 0; i < bx; i++)
      {
        dx = ufont_expand2(mem_rd8(src, si));
        if (flags & 0x20)
          dx &= fg;
        else
          dx = (uint16_t)((dx & fg) | ((uint16_t)~dx & bg));
        ax = (uint16_t)(dx >> 8);
        ax = ufont_ror16(ax, sh);
        if (style == 3)
          mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) ^ ax));
        else
          mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) & ax));
        ax = (uint16_t)(dx & 0xFF);
        ax = ufont_ror16(ax, sh);
        if (style == 3)
          mem_wr16(video, (uint16_t)(di + 1), (uint16_t)(mem_rd16(video, (uint16_t)(di + 1)) ^ ax));
        else
          mem_wr16(video, (uint16_t)(di + 1), (uint16_t)(mem_rd16(video, (uint16_t)(di + 1)) & ax));
        si++;
        di = (uint16_t)(di + 2);
      }
      di = (uint16_t)(row_di + row_add);
      row_add ^= 0xC050;
      si = (uint16_t)(row_si + bx + row_skip);
    }
    while (--r);
  }
  else
  {
    uint16_t r = rows;
    bx = byte_count;
    do
    {
      row_di = di;
      row_si = si;
      for (i = 0; i < bx; i++)
      {
        dx = ufont_expand2(mem_rd8(src, si));
        if (flags & 0x20)
          dx &= fg;
        else
          dx = (uint16_t)((dx & fg) | ((uint16_t)~dx & bg));
        ax = (uint16_t)(dx >> 8);
        ax = ufont_ror16(ax, sh);
        mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) | ax));
        ax = (uint16_t)(dx & 0xFF);
        ax = ufont_ror16(ax, sh);
        mem_wr16(video, (uint16_t)(di + 1), (uint16_t)(mem_rd16(video, (uint16_t)(di + 1)) | ax));
        si++;
        di = (uint16_t)(di + 2);
      }
      di = (uint16_t)(row_di + row_add);
      row_add ^= 0xC050;
      si = (uint16_t)(row_si + bx + row_skip);
    }
    while (--r);
    if (!(flags & 5))
      return;
  }

  if (flags & 4)
  {
    dx = (uint16_t)(x >> 2);
    ax = (uint16_t)(y + height_offset);
    {
      uint16_t tmp = (uint16_t)(ax >> 1);
      tmp = (uint16_t)(tmp << 4);
      dx = (uint16_t)(dx + tmp);
      tmp = (uint16_t)(tmp << 2);
      dx = (uint16_t)(dx + tmp);
    }
    if (ax & 1)
      dx = (uint16_t)(dx + 0x2000);
    di = dx;
    if (shift_mask == 0xFF00)
    {
      cx = byte_count;
      do
      {
        ax = (uint16_t)(0xFFFF & fg);
        mem_wr16(video, di, ax);
        di = (uint16_t)(di + 2);
      }
      while (--cx);
    }
    else
    {
      bx = byte_count;
      do
      {
        ax = ufont_ror16(0xFF00, sh);
        mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) & ax));
        mem_wr16(video, (uint16_t)(di + 1), (uint16_t)(mem_rd16(video, (uint16_t)(di + 1)) & ax));
        dx = (uint16_t)(0xFFFF & fg);
        ax = (uint16_t)(dx >> 8);
        ax = ufont_ror16(ax, sh);
        mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) | ax));
        mem_wr16(video, (uint16_t)(di + 1), (uint16_t)(mem_rd16(video, (uint16_t)(di + 1)) | ax));
        di = (uint16_t)(di + 2);
      }
      while (--bx);
    }
  }
  ufont_draw_bold_underline(ctx, flags);
}

static void ufont_cb_cga2(GlyphContext UFONT_FAR* ctx)
{
  TFontObject UFONT_FAR* font = font_object_at(ctx->font_data);
  uint16_t fg = ctx->fg_word;
  uint16_t flags = ctx->flags;
  uint16_t style = ctx->style;
  uint16_t width_bits = ctx->width_bits;
  uint16_t x = ctx->x;
  uint16_t y = ctx->y;
  uint16_t height_offset = ctx->height_offset;
  uint16_t xor_mask = 0xFFFF;
  uint16_t row_add;
  uint16_t dx, ax, bx, cx;
  uint16_t si, di;
  uint16_t shift_mask, byte_count, rows, row_skip;
  uint16_t row_di, row_si;
  uint8_t sh, mask;
  FarPtr video = make_far(ctx->drv->video_seg, 0);
  FarPtr src = make_far(font->header.bitmap_seg, 0);
  uint16_t i;

  if (fg != 0)
  {
    xor_mask = 0;
    fg = 0xFFFF;
  }
  dx = (uint16_t)(x >> 3);
  ax = (uint16_t)(y >> 1);
  ax = (uint16_t)(ax << 4);
  dx = (uint16_t)(dx + ax);
  ax = (uint16_t)(ax << 2);
  dx = (uint16_t)(dx + ax);
  row_add = 0x2000;
  if (y & 1)
  {
    dx = (uint16_t)(dx + 0x2000);
    row_add = 0xE050;
  }
  mask = (uint8_t)(0xFFu << (uint8_t)((((7 ^ (uint8_t)width_bits) + 1) & 7)));
  sh = (uint8_t)(x & 7);
  shift_mask = (uint16_t)(((uint16_t)mask << 8) | sh);
  byte_count = ufont_ceil8(width_bits);
  rows = font->header.row_count;
  row_skip = (uint16_t)(font->header.row_stride - byte_count);
  di = dx;
  si = ctx->bitmap_ofs;
  cx = shift_mask;

  if (style == 0)
  {
    if (cx == 0xFF00)
    {
      uint16_t r = rows;
      do
      {
        row_di = di;
        row_si = si;
        for (i = 0; i < byte_count; i++)
        {
          if (flags & 0x20)
          {
            uint8_t al = mem_rd8(src, si);
            uint8_t ah = (uint8_t)~al;
            mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & ah));
            al = (uint8_t)(al ^ (uint8_t)xor_mask);
            al = (uint8_t)(al & mem_rd8(src, si));
            mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) | al));
          }
          else
          {
            uint8_t al = (uint8_t)(mem_rd8(src, si) ^ (uint8_t)xor_mask);
            mem_wr8(video, di, al);
          }
          si++;
          di++;
        }
        di = (uint16_t)(row_di + row_add);
        row_add ^= 0xC050;
        si = (uint16_t)(row_si + byte_count + row_skip);
      }
      while (--r);
    }
    else
    {
      uint16_t r = rows;
      bx = byte_count;
      do
      {
        row_di = di;
        row_si = si;
        for (i = 0; i < bx; i++)
        {
          if (flags & 0x20)
          {
            ax = mem_rd8(src, si);
            ax = ufont_ror16(ax, sh);
            ax = (uint16_t)~ax;
            mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) & ax));
            ax = (uint16_t)((uint8_t)(mem_rd8(src, si) ^ (uint8_t)xor_mask) & mem_rd8(src, si));
            ax = ufont_ror16(ax, sh);
            mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) | ax));
          }
          else
          {
            mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) & ufont_ror16(0xFF00, sh)));
            ax = (uint16_t)(mem_rd8(src, si) ^ (uint8_t)xor_mask);
            ax = ufont_ror16(ax, sh);
            mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) | ax));
          }
          si++;
          di++;
        }
        di = (uint16_t)(row_di + row_add);
        row_add ^= 0xC050;
        si = (uint16_t)(row_si + bx + row_skip);
      }
      while (--r);
    }
  }
  else if (style == 3)
  {
    uint16_t r = rows;
    bx = byte_count;
    do
    {
      row_di = di;
      row_si = si;
      for (i = 0; i < bx; i++)
      {
        ax = (uint16_t)(mem_rd8(src, si) ^ (uint8_t)xor_mask);
        ax = ufont_ror16(ax, sh);
        mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) ^ ax));
        si++;
        di++;
      }
      di = (uint16_t)(row_di + row_add);
      row_add ^= 0xC050;
      si = (uint16_t)(row_si + bx + row_skip);
    }
    while (--r);
  }
  else if (style == 1)
  {
    uint16_t r = rows;
    uint8_t invmask = (uint8_t)~mask;
    bx = (uint16_t)(byte_count - 1);
    do
    {
      row_di = di;
      row_si = si;
      for (i = 0; i < bx; i++)
      {
        ax = (uint16_t)(mem_rd8(src, si) ^ (uint8_t)xor_mask);
        ax = (uint16_t)(ax | 0xFF00);
        ax = ufont_ror16(ax, sh);
        mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) & ax));
        si++;
        di++;
      }
      ax = (uint16_t)(mem_rd8(src, si) ^ (uint8_t)xor_mask);
      ax = (uint16_t)(ax & invmask);
      ax = (uint16_t)(ax | 0xFF00);
      ax = ufont_ror16(ax, sh);
      mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) & ax));
      si++;
      di = (uint16_t)(row_di + row_add);
      row_add ^= 0xC050;
      si = (uint16_t)(row_si + bx + 1 + row_skip);
    }
    while (--r);
  }
  else
  {
    uint16_t r = rows;
    bx = byte_count;
    do
    {
      row_di = di;
      row_si = si;
      for (i = 0; i < bx; i++)
      {
        ax = (uint16_t)(mem_rd8(src, si) ^ (uint8_t)xor_mask);
        ax = ufont_ror16(ax, sh);
        mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) | ax));
        si++;
        di++;
      }
      di = (uint16_t)(row_di + row_add);
      row_add ^= 0xC050;
      si = (uint16_t)(row_si + bx + row_skip);
    }
    while (--r);
    if (!(flags & 5))
      return;
  }

  if (flags & 4)
  {
    dx = (uint16_t)(x >> 3);
    ax = (uint16_t)(y + height_offset);
    {
      uint16_t tmp = (uint16_t)(ax >> 1);
      tmp = (uint16_t)(tmp << 4);
      dx = (uint16_t)(dx + tmp);
      tmp = (uint16_t)(tmp << 2);
      dx = (uint16_t)(dx + tmp);
    }
    if (ax & 1)
      dx = (uint16_t)(dx + 0x2000);
    di = dx;
    if (shift_mask == 0xFF00)
    {
      cx = byte_count;
      do
      {
        uint8_t al = 0xFF;
        mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & (uint8_t)~al));
        al = (uint8_t)(0xFF ^ (uint8_t)xor_mask);
        mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) | al));
        di++;
      }
      while (--cx);
    }
    else
    {
      bx = byte_count;
      do
      {
        ax = ufont_ror16(0xFF00, sh);
        ax = (uint16_t)~ax;
        mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) & ax));
        ax = (uint16_t)(0xFF ^ (uint8_t)xor_mask);
        ax = ufont_ror16(ax, sh);
        mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) | ax));
        di++;
      }
      while (--bx);
    }
  }
  ufont_draw_bold_underline(ctx, flags);
}
