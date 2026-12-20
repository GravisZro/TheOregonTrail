/* MDA/CRTC helper and Hercules mono rasterizer callback. */

static void ufont_set_mda_crtc_mode(uint8_t mode)
{
  uint16_t fill = (mode == 2) ? 0 : 0x0720;
  uint16_t words = (mode == 2) ? 0x4000 : 0x07D0;
  FarPtr video = make_far(0xB000, 0);
  uint16_t i;

  outportb(0x03B8, mode);
  for (i = 0; i < 12; i++)
  {
    outportb(0x03B4, (uint8_t)i);
    outportb(0x03B5, (mode == 2) ? U.crtc_table_a[i] : U.crtc_table_b[i]);
  }
  for (i = 0; i < words; i++)
    mem_wr16(video, (uint16_t)(i * 2), fill);
  outportb(0x03B8, (uint8_t)(mode + 8));
}

static void ufont_cb_hercules(GlyphContext UFONT_FAR* ctx)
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
  uint16_t byte_count = ufont_ceil8(width_bits);
  uint16_t rows = font->header.row_count;
  uint16_t row_skip = (uint16_t)(font->header.row_stride - byte_count);
  uint16_t di, si, dx;
  uint16_t shift_mask;
  uint8_t sh, mask, bank_left;
  FarPtr video = make_far(ctx->drv->video_seg, 0);
  FarPtr src = make_far(font->header.bitmap_seg, 0);

  if (fg != 0)
  {
    xor_mask = 0;
    fg = 0xFFFF;
  }
  mask = (uint8_t)(0xFFu << (uint8_t)((((7 ^ (uint8_t)width_bits) + 1) & 7)));
  sh = (uint8_t)(x & 7);
  shift_mask = (uint16_t)(((uint16_t)mask << 8) | sh);
  bank_left = (uint8_t)(4 - (y & 3));
  {
    uint16_t off;
    uint16_t ax, bx;
    off = (uint16_t)(ctx->drv->page_size * ctx->page);
    ax = (uint16_t)(y >> 2);
    dx = (uint16_t)(ax * 0x5A);
    bx = (uint16_t)(((y & 3) << 13) | (x >> 3));
    di = (uint16_t)(off + dx + bx);
  }
  si = ctx->bitmap_ofs;

  while (rows != 0)
  {
    ufont_draw_row_1bpp(video, di, src, si, byte_count, flags, style, xor_mask, sh, mask, shift_mask);
    si = (uint16_t)(si + byte_count + row_skip);
    di = (uint16_t)(di + 0x2000);
    if (--bank_left == 0)
    {
      di = (uint16_t)(di - 0x7FA6);
      bank_left = 4;
    }
    rows--;
  }
  if (style == 2 && !(flags & 5))
    return;
  if (flags & 4)
  {
    uint16_t t = (uint16_t)(y + height_offset);
    uint16_t off = (uint16_t)(ctx->drv->page_size * ctx->page);
    uint16_t ax = (uint16_t)(t >> 2);
    uint16_t bx = (uint16_t)(((t & 3) << 13) | (x >> 3));
    di = (uint16_t)(off + (uint16_t)(ax * 0x5A) + bx);
    if (shift_mask == 0xFF00)
    {
      uint16_t i;
      for (i = 0; i < byte_count; i++)
      {
        mem_wr8(video, di, (uint8_t)((mem_rd8(video, di) & 0x00) | (uint8_t)(0xFF ^ (uint8_t)xor_mask)));
        di++;
      }
    }
    else
    {
      uint16_t i;
      for (i = 0; i < byte_count; i++)
      {
        uint16_t v = ufont_ror16(0x00FF, sh);
        v = (uint16_t)~v;
        mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) & v));
        v = (uint16_t)(0xFF ^ (uint8_t)xor_mask);
        v = ufont_ror16(v, sh);
        mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) | v));
        di++;
      }
    }
  }
  ufont_draw_bold_underline(ctx, flags);
}
