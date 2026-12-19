/* Shared helpers for UFONT video backends. */

static uint16_t ufont_ror16(uint16_t v, uint8_t n)
{
  n &= 15;
  if (n == 0)
    return v;
  return (uint16_t)((uint16_t)(v >> n) | (uint16_t)(v << (16 - n)));
}

static uint16_t ufont_rol16(uint16_t v, uint8_t n)
{
  n &= 15;
  if (n == 0)
    return v;
  return (uint16_t)((uint16_t)(v << n) | (uint16_t)(v >> (16 - n)));
}

static uint16_t ufont_swap16(uint16_t v)
{
  return (uint16_t)((uint16_t)(v << 8) | (uint16_t)(v >> 8));
}

static uint16_t ufont_expand2(uint8_t b)
{
  uint16_t r = 0;
  int i;
  for (i = 7; i >= 0; i--)
  {
    r = (uint16_t)(r << 2);
    if (b & (uint8_t)(1u << i))
      r |= 3;
  }
  return r;
}

static uint16_t ufont_ceil8(uint16_t bits)
{
  uint16_t n = (uint16_t)(bits >> 3);
  if ((uint16_t)(n << 3) != bits)
    n++;
  return n;
}

static void ufont_draw_bold_underline(GlyphContext UFONT_FAR* ctx, uint16_t flags)
{
  if (flags & 1)
  {
    ctx->slot_rec->flags = 0x20;
    DrawGlyph(ctx->ch, (uint16_t)(ctx->x + 1), ctx->y);
    ctx->slot_rec->flags = flags;
  }
}

static void ufont_draw_row_8bpp(FarPtr video, uint16_t di, FarPtr src, uint16_t si, uint16_t width_bits, uint8_t fg,
                                uint8_t bg, uint16_t flags, uint16_t style)
{
  uint16_t left = width_bits;
  while (left > 0)
  {
    uint16_t take = (left > 8) ? 8 : left;
    uint8_t bits = mem_rd8(src, si);
    uint16_t k;
    si++;
    for (k = 0; k < take; k++)
    {
      uint8_t bit = (uint8_t)(bits & 0x80);
      bits = (uint8_t)(bits << 1);
      if (style == 0)
      {
        if (bit)
          mem_wr8(video, di, fg);
        else if (!(flags & 0x20))
          mem_wr8(video, di, bg);
      }
      else if (style == 3)
      {
        if (bit)
          mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) ^ fg));
        else if (!(flags & 0x20))
          mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) ^ bg));
      }
      else if (style == 1)
      {
        if (bit)
          mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & fg));
        else if (!(flags & 0x20))
          mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & bg));
      }
      else
      {
        if (bit)
          mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) | fg));
        else if (!(flags & 0x20))
          mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) | bg));
      }
      di++;
    }
    left = (uint16_t)(left - take);
  }
}

static void ufont_draw_row_1bpp(FarPtr video, uint16_t di, FarPtr src, uint16_t si, uint16_t byte_count, uint16_t flags,
                                uint16_t style, uint16_t xor_mask, uint8_t sh, uint8_t mask, uint16_t shift_mask)
{
  uint16_t i;
  uint16_t ax, bx;
  uint8_t al;

  if (style == 0)
  {
    if (shift_mask == 0xFF00)
    {
      for (i = 0; i < byte_count; i++)
      {
        if (flags & 0x20)
        {
          al = mem_rd8(src, si);
          mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) & (uint8_t)~al));
          al = (uint8_t)(al ^ (uint8_t)xor_mask);
          al = (uint8_t)(al & mem_rd8(src, si));
          mem_wr8(video, di, (uint8_t)(mem_rd8(video, di) | al));
        }
        else
        {
          al = (uint8_t)(mem_rd8(src, si) ^ (uint8_t)xor_mask);
          mem_wr8(video, di, al);
        }
        si++;
        di++;
      }
    }
    else
    {
      for (i = 0; i < byte_count; i++)
      {
        if (flags & 0x20)
        {
          ax = mem_rd8(src, si);
          ax = (uint16_t)~ufont_ror16(ax, sh);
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
    }
  }
  else if (style == 3)
  {
    for (i = 0; i < byte_count; i++)
    {
      ax = (uint16_t)(mem_rd8(src, si) ^ (uint8_t)xor_mask);
      ax = ufont_ror16(ax, sh);
      mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) ^ ax));
      si++;
      di++;
    }
  }
  else if (style == 1)
  {
    uint8_t invmask = (uint8_t)~mask;
    bx = (uint16_t)(byte_count - 1);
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
  }
  else
  {
    for (i = 0; i < byte_count; i++)
    {
      ax = (uint16_t)(mem_rd8(src, si) ^ (uint8_t)xor_mask);
      ax = ufont_ror16(ax, sh);
      mem_wr16(video, di, (uint16_t)(mem_rd16(video, di) | ax));
      si++;
      di++;
    }
  }
}
