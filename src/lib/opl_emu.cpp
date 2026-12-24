/* Small C wrapper around the Nuked OPL3 core used by DOSBox Staging's OPL2
   emulation (vendored in src/lib/opl3/opl3.c, src/lib/opl3/opl3.h and src/lib/opl3/wf_rom.h).  We
   configure it in DOSBox's OplMode::Opl2 configuration and preserve the
   buffered register write behaviour used by Opl::WriteReg. */
#include "opl_emu.h"

extern "C"
{
#include "opl3/opl3.h"
}
#include <cstdint>
#include <initializer_list>

static constexpr uint32_t OplSampleRateHz = 49716;

/* DOSBox Staging Opl::Init() calls this after OPL3_Reset() for OPL modes. */
static void initialize_opl_tone_generators(opl3_chip& chip)
{
  /* The first 9 operators are used for 4-op FM synthesis. */
  for (auto four_op_generator : { 0, 1, 2, 6, 7, 8, 12, 13, 14 })
  {
    auto& slot = chip.slot[four_op_generator];
    slot.eg_rout = 511;
    slot.eg_out = 571;
    slot.eg_gen = 3;
    slot.reg_mult = 1;
    slot.reg_ksl = 1;
    slot.reg_tl = 15;
    slot.reg_ar = 15;
    slot.reg_dr = 1;
    slot.reg_sl = 5;
    slot.reg_rr = 3;
  }
  /* The remaining 9 operators are used for 2-op FM synthesis (or as
       modulators for the 4-op channels). */
  for (auto two_op_generator : { 3, 4, 5, 9, 10, 11, 15, 16, 17 })
  {
    auto& slot = chip.slot[two_op_generator];
    slot.eg_rout = 511;
    slot.eg_out = 511;
    slot.eg_gen = 3;
    slot.reg_ksr = 1;
    slot.reg_mult = 1;
    slot.reg_ar = 15;
    slot.reg_dr = 2;
    slot.reg_sl = 7;
    slot.reg_rr = 4;
  }
}

struct OplChip
{
  opl3_chip chip {};
  uint8_t newm = 0;
};

extern "C"
{
  void* nm_opl_create(void)
  {
    try
    {
      return new OplChip();
    }
    catch (...)
    {
      return nullptr;
    }
  }

  void nm_opl_destroy(void* chip)
  {
    delete static_cast<OplChip*>(chip);
  }

  void nm_opl_reset(void* chip)
  {
    nm_opl_reset_at_rate(chip, OplSampleRateHz);
  }

  void nm_opl_reset_at_rate(void* chip, uint32_t sampleRate)
  {
    if (!chip)
      return;
    OplChip* c = static_cast<OplChip*>(chip);
    c->newm = 0; // DOSBox OplMode::Opl2
    if (sampleRate == 0)
      sampleRate = OplSampleRateHz;
    OPL3_Reset(&c->chip, sampleRate);
    initialize_opl_tone_generators(c->chip);
  }

  void nm_opl_write(void* chip, uint8_t reg, uint8_t value)
  {
    if (!chip)
      return;
    OplChip* c = static_cast<OplChip*>(chip);
    OPL3_WriteRegBuffered(&c->chip, reg, value);
    if (reg == 0x05)
      c->newm = value & 0x01;
  }

  uint32_t nm_opl_sample_rate(void* chip)
  {
    (void)chip;
    return OplSampleRateHz;
  }

  void nm_opl_generate(void* chip, int16_t* out, int count)
  {
    if (!chip || !out || count <= 0)
      return;
    OplChip* c = static_cast<OplChip*>(chip);
    for (int i = 0; i < count; i++)
    {
      int16_t stereo[2];
      OPL3_GenerateStream(&c->chip, stereo, 1);
      /* OPL2 is mono; DOSBox Staging creates a non-stereo mixer channel for
           OplMode::Opl2, whose left sample is the OPL2 output. */
      out[i] = stereo[0];
    }
  }
}
