/* EGA/VGA planar rasterizer callback. */

static void ufont_cb_ega_planar(GlyphContext UFONT_FAR* ctx)
{
  TFontObject UFONT_FAR* font = font_object_at(ctx->font_data);
  uint16_t row_bytes = (uint16_t)(ctx->drv->width >> 3);
  uint16_t fg = ctx->fg_word;
  uint16_t bg = ctx->bg_word;
  uint16_t flags = ctx->flags;
  uint16_t style = ctx->style;
  uint16_t width_bits = ctx->width_bits;
  uint16_t x = ctx->x;
  uint16_t y = ctx->y;
  uint16_t height_offset = ctx->height_offset;
  uint16_t byte_count = ufont_ceil8(width_bits);
  uint16_t rows = font->header.row_count;
  uint16_t row_stride = font->header.row_stride;
  uint16_t row_skip = (uint16_t)(row_stride - byte_count);
  uint16_t di, si, dx;
  uint16_t shift_state;
  uint8_t sh, mask;
  uint8_t b1e = 0, b20 = 0;
  uint8_t hi_fg = (uint8_t)fg;
  uint8_t hi_bg = (uint8_t)bg;
  uint16_t off;
  uint16_t row_di;
  FarPtr video = make_far(ctx->drv->video_seg, 0);
  FarPtr src = make_far(font->header.bitmap_seg, 0);

  outportb(0x03C4, 2);
  outportb(0x03C5, 0x0F);
  off = (uint16_t)(ctx->drv->page_size * ctx->page);
  dx = (uint16_t)(x >> 3);
  off = (uint16_t)(off + dx);
  {
    uint16_t ax = y;
    if (row_bytes == 0x50)
    {
      ax = (uint16_t)(ax << 4);
      off = (uint16_t)(off + ax);
      ax = (uint16_t)(ax << 2);
      off = (uint16_t)(off + ax);
    }
    else if (row_bytes == 0x64)
    {
      ax = (uint16_t)(ax << 2);
      off = (uint16_t)(off + ax);
      ax = (uint16_t)(ax << 3);
      off = (uint16_t)(off + ax);
      ax = (uint16_t)(ax << 1);
      off = (uint16_t)(off + ax);
    }
    else
    {
      ax = (uint16_t)(ax << 3);
      off = (uint16_t)(off + ax);
      ax = (uint16_t)(ax << 2);
      off = (uint16_t)(off + ax);
    }
  }
  di = off;
  mask = (uint8_t)(0xFFu << (uint8_t)((((7 ^ (uint8_t)width_bits) + 1) & 7)));
  sh = (uint8_t)(((x ^ 7) + 1) & 7);
  shift_state = (uint16_t)(((uint16_t)mask << 8) | sh);

  outportb(0x03CE, 3);
  outportb(0x03CF, (uint8_t)(style << 3));
  outportb(0x03CE, 5);
  outportb(0x03CF, 0x0A);
  outportb(0x03CE, 7);
  outportb(0x03CF, 0);

  si = ctx->bitmap_ofs;

  if (shift_state == 0xFF00)
  {
    uint16_t r = rows;
    do
    {
      uint16_t i;
      row_di = di;
      for (i = 0; i < byte_count; i++)
      {
        uint8_t ah = mem_rd8(src, si);
        outportb(0x03CE, 8);
        outportb(0x03CF, ah);
        mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & hi_fg));
        if (!(flags & 0x20))
        {
          outportb(0x03CE, 8);
          outportb(0x03CF, (uint8_t)~ah);
          mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & hi_bg));
        }
        si++;
        di++;
      }
      di = (uint16_t)(row_di + row_bytes);
      si = (uint16_t)(si + row_skip);
    }
    while (--r);
  }
  else
  {
    uint16_t ax_init, bx_init;
    uint16_t cnt;
    uint16_t r = rows;
    bx_init = 0x00FF;
    ax_init = (uint16_t)(int16_t)(int8_t)mask;
    if (byte_count == 1)
    {
      bx_init = (uint16_t)((bx_init & 0xFF00) | mask);
      ax_init = (uint16_t)((uint16_t)mask << 8);
    }
    ax_init = (uint16_t)(ax_init << sh);
    bx_init = (uint16_t)(bx_init << sh);
    b1e = (uint8_t)(ax_init >> 8);
    b20 = (uint8_t)ax_init;
    {
      uint8_t b0a = (uint8_t)(bx_init >> 8);
      shift_state = (uint16_t)((uint16_t)(shift_state & 0xFF00) | b0a);
    }
    cnt = byte_count;
    while (r != 0)
    {
      uint16_t ax;
      uint16_t b = cnt;
      uint16_t row_si = si;
      row_di = di;
      ax = mem_rd16(src, si);
      si++;
      if (sh != 0)
      {
        ax = ufont_rol16(ax, sh);
        {
          uint8_t ah = (uint8_t)(ax >> 8);
          ah = (uint8_t)(ah & (uint8_t)shift_state);
          outportb(0x03CE, 8);
          outportb(0x03CF, ah);
          mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & hi_fg));
          if (!(flags & 0x20))
          {
            outportb(0x03CE, 8);
            outportb(0x03CF, (uint8_t)((uint8_t)~ah & (uint8_t)shift_state));
            mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & hi_bg));
          }
          di++;
          b--;
        }
        b--;
        if ((int16_t)b <= 0)
          goto ega_last_bytes;
      }
      else
      {
        b--;
        if (b == 0)
          goto ega_last_bytes;
        b--;
        if ((int16_t)b <= 0)
          goto ega_last_bytes;
      }
      do
      {
        uint8_t ah = (uint8_t)(ax & 0xFF);
        if (b == 0)
          break;
        outportb(0x03CE, 8);
        outportb(0x03CF, ah);
        mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & hi_fg));
        if (!(flags & 0x20))
        {
          outportb(0x03CE, 8);
          outportb(0x03CF, (uint8_t)~ah);
          mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & hi_bg));
        }
        di++;
        ax = mem_rd16(src, si);
        si++;
        ax = ufont_rol16(ax, sh);
        b--;
      }
      while (b != 0);
    ega_last_bytes:
    {
      uint8_t t = (uint8_t)(ax & 0xFF);
      uint8_t u = (uint8_t)(ax >> 8);
      outportb(0x03CE, 8);
      outportb(0x03CF, (uint8_t)(t & b1e));
      mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & hi_fg));
      if (!(flags & 0x20))
      {
        outportb(0x03CE, 8);
        outportb(0x03CF, (uint8_t)((uint8_t)~t & b1e));
        mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & hi_bg));
      }
      outportb(0x03CE, 8);
      outportb(0x03CF, (uint8_t)(u & b20));
      mem_wr8(video, (uint16_t)(di + 1), (uint8_t)(mem_rd8(video, (uint16_t)(di + 1)) & hi_fg));
      if (!(flags & 0x20))
      {
        outportb(0x03CE, 8);
        outportb(0x03CF, (uint8_t)((uint8_t)~u & b20));
        mem_wr8(video, (uint16_t)(di + 1), (uint8_t)(mem_rd8(video, (uint16_t)(di + 1)) & hi_bg));
      }
    }
      si = (uint16_t)(row_si + row_stride);
      di = (uint16_t)(row_di + row_bytes);
      r--;
    }
  }

  if (flags & 4)
  {
    uint16_t uoff = (uint16_t)(off + (uint16_t)(height_offset * row_bytes));
    uint16_t cx = byte_count;
    di = uoff;
    if (shift_state == 0xFF00)
    {
      outportb(0x03CE, 8);
      outportb(0x03CF, 0xFF);
      while (cx-- != 0)
      {
        mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & hi_fg));
        di++;
      }
    }
    else
    {
      uint8_t bl = (uint8_t)shift_state;
      uint8_t bh = hi_fg;
      outportb(0x03CE, 8);
      outportb(0x03CF, 0xFF);
      if (bl != 0)
      {
        outportb(0x03CE, 8);
        outportb(0x03CF, (uint8_t)(0xFF & (uint8_t)shift_state));
        mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & bh));
        di++;
        cx--;
      }
      cx--;
      if ((int16_t)cx > 0)
      {
        do
        {
          outportb(0x03CE, 8);
          outportb(0x03CF, 0xFF);
          mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & bh));
          di++;
        }
        while (--cx != 0);
      }
      outportb(0x03CE, 8);
      outportb(0x03CF, b1e);
      mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & bh));
      outportb(0x03CE, 8);
      outportb(0x03CF, b20);
      mem_wr8(video, (uint16_t)(di + 1), (uint8_t)(mem_rd8(video, (uint16_t)(di + 1)) & bh));
    }
  }
  ufont_draw_bold_underline(ctx, flags);

  outportb(0x03C4, 2);
  outportb(0x03C5, 0x0F);
  outportb(0x03CE, 8);
  outportb(0x03CF, 0xFF);
  outportb(0x03CE, 3);
  outportb(0x03CF, 0);
  outportb(0x03CE, 5);
  outportb(0x03CF, 0);
  outportb(0x03CE, 7);
  outportb(0x03CF, 0x0F);
}
