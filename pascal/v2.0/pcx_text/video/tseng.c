/* Tseng banked 256-colour rasterizer callback. */

static void ufont_tseng_bank(uint8_t bank)
{
  uint16_t al, bl;
  outportb(0x03C4, 0xF9);
  outportb(0x03C5, (uint8_t)(bank & 1));
  bl = (uint16_t)((bank & 2) << 4);
  al = inportb(0x03CC);
  al &= 0xDF;
  bl |= al;
  outportb(0x03C2, (uint8_t)bl);
  outportb(0x03C4, 0xF6);
  al = inportb(0x03C5);
  bl = (uint16_t)((bank >> 2) + 7);
  bl = (uint16_t)~bl;
  bl &= 5;
  al &= 0xF0;
  al |= bl;
  outportb(0x03C5, (uint8_t)al);
}

static void ufont_cb_tseng(GlyphContext UFONT_FAR* ctx)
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
  uint32_t off = ufont_add32_u16(ufont_mul16(row_width, y), x);
  uint8_t page_reg = (uint8_t)ufont_hi16(off);
  uint16_t di = ufont_lo16(off);
  uint16_t si = ctx->bitmap_ofs;
  uint16_t row_gap = (uint16_t)(row_width - width_bits);
  FarPtr video = make_far(ctx->drv->video_seg, 0);
  FarPtr src = make_far(font->header.bitmap_seg, 0);

  outportb(0x03C4, 6);
  outportb(0x03C5, 0xEA);
  ufont_tseng_bank(page_reg);
  while (rows != 0)
  {
    uint16_t left = width_bits;
    while (left > 0)
    {
      uint16_t take = (left > 8) ? 8 : left;
      uint8_t bits = mem_rd8(src, si++);
      uint16_t k;
      for (k = 0; k < take; k++)
      {
        uint8_t bit = (uint8_t)(bits & 0x80);
        bits = (uint8_t)(bits << 1);
        if (style == 0)
        {
          if (bit)
            mem_wr8(video, di, (uint8_t)fg);
          else if (!(flags & 0x20))
            mem_wr8(video, di, (uint8_t)bg);
        }
        else if (style == 3)
        {
          if (bit)
            mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) ^ (uint8_t)fg));
          else if (!(flags & 0x20))
            mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) ^ (uint8_t)bg));
        }
        else if (style == 1)
        {
          if (bit)
            mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & (uint8_t)fg));
          else if (!(flags & 0x20))
            mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & (uint8_t)bg));
        }
        else
        {
          if (bit)
            mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) | (uint8_t)fg));
          else if (!(flags & 0x20))
            mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) | (uint8_t)bg));
        }
        di++;
        if (di == 0)
        {
          page_reg++;
          ufont_tseng_bank(page_reg);
        }
      }
      left = (uint16_t)(left - take);
    }
    si = (uint16_t)(si + row_skip);
    {
      uint16_t old_di = di;
      di = (uint16_t)(di + row_gap);
      if (di < old_di)
      {
        page_reg++;
        ufont_tseng_bank(page_reg);
      }
    }
    rows--;
  }
  if (flags & 4)
  {
    uint32_t uoff = ufont_add32_u16(ufont_mul16(row_width, (uint16_t)(y + height_offset)), x);
    uint16_t i;
    page_reg = (uint8_t)ufont_hi16(uoff);
    di = ufont_lo16(uoff);
    ufont_tseng_bank(page_reg);
    for (i = 0; i < width_bits; i++)
    {
      mem_wr8(video, di, (uint8_t)fg);
      di++;
      if (di == 0)
      {
        page_reg++;
        ufont_tseng_bank(page_reg);
      }
    }
  }
  ufont_draw_bold_underline(ctx, flags);
  page_reg = 0;
  ufont_tseng_bank(page_reg);
  outportb(0x03C4, 6);
  outportb(0x03C5, 0xAE);
}
