/* VGA 256-colour rasterizer callback. */

static void ufont_cb_vga256(GlyphContext UFONT_FAR* ctx)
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
  uint16_t di, si;
  uint16_t bx, dx;
  uint16_t ty;
  FarPtr video = make_far(ctx->drv->video_seg, 0);
  FarPtr src = make_far(font->header.bitmap_seg, 0);

  ty = ufont_swap16(y);
  di = (uint16_t)(ty + (uint16_t)(ty >> 2) + x);
  bx = (uint16_t)(row_width - width_bits);
  dx = (uint16_t)(font->header.row_stride - byte_count);
  si = ctx->bitmap_ofs;

  while (rows != 0)
  {
    ufont_draw_row_8bpp(video, di, src, si, width_bits, (uint8_t)fg, (uint8_t)bg, flags, style);
    di = (uint16_t)(di + width_bits + bx);
    si = (uint16_t)(si + byte_count + dx);
    rows--;
  }

  if (flags & 4)
  {
    uint16_t t = (uint16_t)(y + height_offset);
    ty = ufont_swap16(t);
    di = (uint16_t)(ty + (uint16_t)(ty >> 2) + x);
    {
      uint16_t i;
      for (i = 0; i < width_bits; i++)
      {
        mem_wr8(video, di, (uint8_t)fg);
        di++;
      }
    }
  }
  ufont_draw_bold_underline(ctx, flags);
}
