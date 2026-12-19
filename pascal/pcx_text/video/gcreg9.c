/* GC register-9 banked 256-colour rasterizer callback. */

static void ufont_gc_reg9_bank(uint8_t UFONT_FAR* page_reg)
{
  *page_reg = (uint8_t)(*page_reg + 5);
  outportb(0x03CE, 9);
  outportb(0x03CF, *page_reg);
}

static void ufont_cb_gc_reg9(GlyphContext UFONT_FAR* ctx)
{
  TFontObject UFONT_FAR* font = font_object_at(ctx->font_data);
  uint16_t row_width = ctx->drv->width;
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
  uint16_t row_skip = (uint16_t)(font->header.row_stride - byte_count);
  uint8_t page_reg;
  uint16_t y0, di, si, row_gap;
  FarPtr video = make_far(ctx->drv->video_seg, 0);
  FarPtr src = make_far(font->header.bitmap_seg, 0);

  page_reg = (uint8_t)(y >> 5);
  y0 = (uint16_t)(y & 0x1F);
  page_reg = (uint8_t)(page_reg * 5);
  di = (uint16_t)((uint16_t)(y0 * 640) + x);
  row_gap = (uint16_t)(row_width - width_bits);
  si = ctx->bitmap_ofs;
  outportb(0x03CE, 0x0F);
  outportb(0x03CF, 0x05);
  outportb(0x03CE, 9);
  outportb(0x03CF, page_reg);

  while (rows != 0)
  {
    ufont_draw_row_8bpp(video, di, src, si, width_bits, (uint8_t)fg, (uint8_t)bg, flags, style);
    si = (uint16_t)(si + byte_count + row_skip);
    di = (uint16_t)(di + width_bits + row_gap);
    if (di >= 0x5000)
    {
      ufont_gc_reg9_bank(&page_reg);
      di = x;
    }
    rows--;
  }
  if (flags & 4)
  {
    uint16_t t = (uint16_t)(y + height_offset);
    uint16_t i;
    page_reg = (uint8_t)((t >> 5) * 5);
    di = (uint16_t)((uint16_t)((t & 0x1F) * 640) + x);
    outportb(0x03CE, 9);
    outportb(0x03CF, page_reg);
    for (i = 0; i < width_bits; i++)
    {
      mem_wr8(video, di, (uint8_t)fg);
      di++;
    }
  }
  ufont_draw_bold_underline(ctx, flags);
  outportb(0x03CE, 9);
  outportb(0x03CF, 0);
  outportb(0x03CE, 0x0F);
  outportb(0x03CF, 0);
}
