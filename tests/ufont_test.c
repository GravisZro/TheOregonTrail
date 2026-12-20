#include <stdio.h>
#include <string.h>

#include "../pascal/v2.0/pcx_text/UFONT.C"

UFontData U;

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); return 1; } } while (0)

static int tests_run = 0;
static int failures = 0;

#define RUN_TEST(fn) do { tests_run++; if (fn()) { failures++; } } while (0)

/* ------------------------------------------------------------------------- */
/* Far-pointer and host-I/O shims                                             */
/* ------------------------------------------------------------------------- */
static unsigned char fake_a000[0x10000];
static unsigned char fake_b000[0x10000];
static unsigned char fake_b800[0x10000];
static unsigned char fake_f000[0x10000];
static int hw_mem_enabled = 0;

void *ufont_test_mk_fp(unsigned seg, unsigned off)
{
    if (hw_mem_enabled) {
        switch (seg & 0xFFFFu) {
        case 0xA000: return fake_a000 + (off & 0xFFFFu);
        case 0xB000: return fake_b000 + (off & 0xFFFFu);
        case 0xB800: return fake_b800 + (off & 0xFFFFu);
        case 0xF000: return fake_f000 + (off & 0xFFFFu);
        default: break;
        }
    }
    return (void *)((((unsigned long)seg) << 16) | (off & 0xFFFFu));
}

unsigned ufont_test_fp_seg(const void *p)
{
    return (unsigned)((((unsigned long)p) >> 16) & 0xFFFFu);
}

unsigned ufont_test_fp_off(const void *p)
{
    return (unsigned)(((unsigned long)p) & 0xFFFFu);
}

static unsigned char in_port_value = 0x5A;
static int out8_count = 0, out16_count = 0;
static unsigned last_out8_port, last_out16_port, last_out8_value, last_out16_value;

unsigned char ufont_test_inportb(unsigned port)
{
    (void)port;
    return in_port_value;
}

void ufont_test_outportb(unsigned port, unsigned char v)
{
    out8_count++;
    last_out8_port = port;
    last_out8_value = v;
}

void ufont_test_outport(unsigned port, unsigned v)
{
    out16_count++;
    last_out16_port = port;
    last_out16_value = v;
}

/* ------------------------------------------------------------------------- */
/* DOS/BIOS/EMS interrupt mock                                                */
/* ------------------------------------------------------------------------- */
static unsigned char ems_vector_page[32];
static unsigned char fake_font_mem[0x10000] __attribute__((aligned(65536)));
static unsigned char font_rom[0x400];

static int int9_last_vec = -1;
static X86Regs int9_last_regs;
static int int9_calls = 0;

static int mock_open_fail = 0;
static int mock_read_fail = 0;
static unsigned char mock_file[0x2000];
static unsigned mock_file_len = 0;
static unsigned mock_file_pos = 0;
static unsigned mock_handle = 0x1234;

static unsigned mock_ems_pages = 8;
static unsigned mock_ems_handle = 0x0042;
static unsigned mock_ems_map_handle_pages = 2;
static int mock_ems_fail_status = 0;
static unsigned mock_dos_largest_paras = 0x1000;
static int mock_dos_alloc_fail = 0;
static int mock_ems_alloc_fail = 0;
static int mock_ems_map_fail = 0;
static int mock_ems_release_fail = 0;
static unsigned mock_video_mode = 0x04;

static void set_ah(X86Regs *r, uint8_t v) { r->ax = (uint16_t)((r->ax & 0x00FFu) | ((uint16_t)v << 8)); }

static void mock_reset(void)
{
    memset(&U, 0, sizeof(U));
    memset(&int9_last_regs, 0, sizeof(int9_last_regs));
    int9_last_vec = -1;
    int9_calls = 0;
    mock_open_fail = 0;
    mock_read_fail = 0;
    mock_file_len = 0;
    mock_file_pos = 0;
    mock_handle = 0x1234;
    mock_ems_pages = 8;
    mock_ems_handle = 0x0042;
    mock_ems_map_handle_pages = 2;
    mock_ems_fail_status = 0;
    mock_dos_largest_paras = 0x1000;
    mock_dos_alloc_fail = 0;
    mock_ems_alloc_fail = 0;
    mock_ems_map_fail = 0;
    mock_ems_release_fail = 0;
    mock_video_mode = 0x04;
    out8_count = out16_count = 0;
    memset(fake_font_mem, 0, sizeof(fake_font_mem));
    memset(font_rom, 0xCC, sizeof(font_rom));
    memset(fake_a000, 0, sizeof(fake_a000));
    memset(fake_b000, 0, sizeof(fake_b000));
    memset(fake_b800, 0, sizeof(fake_b800));
    memset(fake_f000, 0, sizeof(fake_f000));
    hw_mem_enabled = 0;
    memset(ems_vector_page, 0, sizeof(ems_vector_page));
    memcpy(ems_vector_page + 0x0A, "EMMXXXX0", 8);
}

void ufont_x86_int(uint8_t vec, X86Regs UFONT_FAR *rp)
{
    X86Regs *r = (X86Regs *)rp;
    int9_calls++;
    int9_last_vec = vec;
    int9_last_regs = *r;
    r->flags &= ~1u;

    if (vec == 0x21) {
        uint8_t ah = REG_AH(*r);
        if (r->ax == 0x3567) { /* get int 67 vector */
            r->es = (uint16_t)FP_SEG(ems_vector_page);
            r->bx = (uint16_t)FP_OFF(ems_vector_page);
            return;
        }
        switch (ah) {
        case 0x3D:
            if (mock_open_fail) { r->flags |= 1u; return; }
            mock_file_pos = 0;
            r->ax = mock_handle;
            return;
        case 0x3F: {
            unsigned char *dst = (unsigned char *)MK_FP(r->ds, r->dx);
            unsigned n = r->cx;
            if (mock_read_fail) { r->flags |= 1u; r->ax = 0; return; }
            if (mock_file_pos > mock_file_len) mock_file_pos = mock_file_len;
            if (n > mock_file_len - mock_file_pos) n = mock_file_len - mock_file_pos;
            memcpy(dst, mock_file + mock_file_pos, n);
            mock_file_pos += n;
            r->ax = (uint16_t)n;
            return;
        }
        case 0x42: {
            unsigned long off = ((unsigned long)r->cx << 16) | r->dx;
            if (REG_AL(*r) == 0) mock_file_pos = (unsigned)off;
            else if (REG_AL(*r) == 1) mock_file_pos += (unsigned)off;
            else mock_file_pos = mock_file_len > (unsigned)off ? mock_file_len - (unsigned)off : 0;
            r->ax = (uint16_t)mock_file_pos;
            r->dx = (uint16_t)(mock_file_pos >> 16);
            return;
        }
        case 0x3E:
            return;
        case 0x48:
            if (r->bx == 0xFFFF) {
                r->bx = (uint16_t)mock_dos_largest_paras;
                return;
            }
            if (mock_dos_alloc_fail) { r->flags |= 1u; return; }
            r->ax = (uint16_t)FP_SEG(fake_font_mem);
            return;
        case 0x49:
            return;
        default:
            return;
        }
    } else if (vec == 0x67) {
        uint8_t ah = REG_AH(*r);
        if (mock_ems_fail_status) { r->ax = (uint16_t)((mock_ems_fail_status << 8) | 0x80); return; }
        switch (ah) {
        case 0x40: set_ah(r, 0); return;
        case 0x41: r->bx = (uint16_t)FP_SEG(fake_font_mem); set_ah(r, 0); return;
        case 0x42: r->bx = (uint16_t)mock_ems_pages; set_ah(r, 0); return;
        case 0x43:
            if (mock_ems_alloc_fail) { set_ah(r, 0x8A); return; }
            r->dx = (uint16_t)mock_ems_handle; set_ah(r, 0); return;
        case 0x44:
            if (mock_ems_map_fail) { set_ah(r, 0x8A); return; }
            set_ah(r, 0); return;
        case 0x45:
            if (mock_ems_release_fail) { set_ah(r, 0x8A); return; }
            set_ah(r, 0); return;
        case 0x4B:
            r->bx = (uint16_t)mock_ems_map_handle_pages; set_ah(r, 0); return;
        case 0x4C:
            r->bx = (uint16_t)mock_ems_map_handle_pages; set_ah(r, 0); return;
        default:
            set_ah(r, 0); return;
        }
    } else if (vec == 0x10) {
        uint8_t ah = REG_AH(*r);
        if (ah == 0x0F) {
            r->ax = (uint16_t)((r->ax & 0xFF00) | mock_video_mode);
        } else if (ah == 0x00) {
            mock_video_mode = REG_AL(*r);
        } else if (r->ax == 0x1130) {
            r->es = (uint16_t)FP_SEG(font_rom);
            r->bp = (uint16_t)FP_OFF(font_rom);
        }
        return;
    } else if (vec == 0x17) {
        return;
    }
}

/* ------------------------------------------------------------------------- */
/* Test helpers                                                               */
/* ------------------------------------------------------------------------- */
static unsigned char *make_far_buffer(void *p)
{
    return (unsigned char *)p;
}

static FarPtr fp_of(void *p)
{
    return make_far((uint16_t)FP_SEG(p), (uint16_t)FP_OFF(p));
}

static void setup_minimal_font_file(void)
{
    memset(mock_file, 0, sizeof(mock_file));
    mock_file_len = 0x400;
    mock_file_pos = 0;
    /* Header fields used by CalcFontFileSize and LoadFontData. */
    mock_file[0x24] = 0; mock_file[0x25] = 0; /* first char 0 */
    mock_file[0x26] = 0; mock_file[0x27] = 0; /* last char 0 */
    mock_file[0x32] = 8; mock_file[0x33] = 0; /* fixed advance */
    mock_file[0x48] = 0x54; mock_file[0x49] = 0; /* table offset */
    mock_file[0x4C] = 0x56; mock_file[0x4D] = 0x02; /* bitmap offset 0x256 */
    mock_file[0x50] = 1; mock_file[0x51] = 0; /* row read size */
    mock_file[0x52] = 1; mock_file[0x53] = 0; /* row count */
    /* Bit-offset table at 0x54: entry 0 = 0, entry 1 = 8. */
    mock_file[0x54] = 0; mock_file[0x55] = 0;
    mock_file[0x56] = 8; mock_file[0x57] = 0;
    /* One bitmap byte at 0x256 area (font size calculation table overlaps?). */
    mock_file[0x256] = 0xAA;
}

static int setup_active_builtin_font(void)
{
    int slot;
    mock_reset();
    InitLibrary();
    InstallDrivers();
    slot = CreateBuiltinFont(1, 3);
    if (slot < 0) return -1;
    if (SelectFont((uint16_t)slot) != 0) return -1;
    return slot;
}

/* ------------------------------------------------------------------------- */
/* Static helper tests                                                        */
/* ------------------------------------------------------------------------- */
static int test_table_helpers(void)
{
    CHECK(version_byte(0) == '1');
    CHECK(version_byte(1) == '.');
    CHECK(version_byte(2) == '0');
    CHECK(version_byte(3) == '1');
    CHECK(version_byte(4) == 0);
    CHECK(ems_byte(0) == 'E');
    CHECK(ems_byte(7) == '0');
    CHECK(ems_byte(8) == 0);
    CHECK(color_init_byte(0) == 0x00);
    CHECK(color_init_byte(1) == 0x55);
    CHECK(color_init_byte(2) == 0xAA);
    CHECK(color_init_byte(3) == 0xFF);
    CHECK(crtc_a_byte(0) == 0x35);
    CHECK(crtc_a_byte(10) == 0x00);
    CHECK(crtc_b_byte(0) == 0x61);
    CHECK(crtc_b_byte(10) == 0x0B);
    return 0;
}

static int test_arithmetic_helpers(void)
{
    uint32_t v;
    CHECK(make_far(0x1234, 0x5678).seg == 0x1234);
    CHECK(make_far(0x1234, 0x5678).off == 0x5678);
    CHECK(ufont_mul16(0x1234, 0x5678) == 0x1234UL * 0x5678UL);
    v = ufont_add32_u16(0x0000FFFFUL, 1);
    CHECK(v == 0x00010000UL);
    CHECK(ufont_shl_u16(0x1234, 4) == 0x00012340UL);
    CHECK(ufont_shl_u16(0x1234, 0) == 0x1234UL);
    CHECK(ufont_hi16(0x12345678UL) == 0x1234);
    CHECK(ufont_lo16(0x12345678UL) == 0x5678);
    return 0;
}

static int test_memory_helpers(void)
{
    unsigned char buffer[32];
    FarPtr p = fp_of(buffer);
    unsigned char *q;
    uint16_t w = 0xABCD;
    uint8_t b = 0x12;
    uint8_t bytes[0x18];
    memset(bytes, 0, sizeof(bytes));
    bytes[0] = 0x34; bytes[1] = 0x12; bytes[2] = 0x78; bytes[3] = 0x56;

    memset(buffer, 0, sizeof(buffer));
    ufont_zero(buffer, sizeof(buffer));
    CHECK(buffer[0] == 0 && buffer[31] == 0);
    mem_wr8(p, 1, b);
    CHECK(mem_rd8(p, 1) == b);
    mem_wr16(p, 2, w);
    CHECK(mem_rd16(p, 2) == w);
    mem_wr8(p, 4, 0x77);
    CHECK(mem_rd8(p, 4) == 0x77);
    mem_wr16(p, 6, 0x1234);
    CHECK(mem_rd16(p, 6) == 0x1234);
    CHECK(mem_rd16(fp_of(bytes), 0) == 0x1234);
    CHECK(farptr_of(bytes).off == (uint16_t)FP_OFF(bytes));
    CHECK(farptr_of(bytes).seg == (uint16_t)FP_SEG(bytes));
    mem_wr8(p, 0, 0);
    ufont_copy_slot((TSlotRec *)MK_FP(p.seg, p.off), (const TSlotRec *)bytes);
    memcpy(buffer, bytes, sizeof(bytes));
    p = fp_of(buffer);
    /* q is only used to prove MK_FP pointer reconstruction round-trips. */
    q = (unsigned char *)MK_FP(p.seg, p.off);
    CHECK(q == buffer);
    return 0;
}

static int test_copy_pascal_name(void)
{
    unsigned char src[8] = {3, 'A', 'B', 'C', 0, 0, 0, 0};
    char dst[16];
    FarPtr fp = fp_of(src);
    memset(dst, 0x7F, sizeof(dst));
    CHECK(copy_pascal_name(fp, dst, 2) == 2);
    CHECK(strcmp(dst, "AB") == 0);
    memset(dst, 0x7F, sizeof(dst));
    CHECK(copy_pascal_name(fp, dst, 15) == 3);
    CHECK(strcmp(dst, "ABC") == 0);
    return 0;
}

static int test_resolver_helpers(void)
{
    TDriverRec UFONT_FAR *drv;
    TSlotRec UFONT_FAR *slot;
    mock_reset();
    InitLibrary();
    CHECK(ufont_resolve_driver_record(0, &drv) == 0 && drv == &U.mode_table[0]);
    CHECK(ufont_resolve_driver_record(0x15, &drv) == 0);
    CHECK(ufont_resolve_driver_record(0x16, &drv) == UFONT_ERR_INVALID_MODE);
    U.mode_table[3].index_byte = 4;
    CHECK(ufont_resolve_driver_record(3, &drv) == UFONT_ERR_FONT_RANGE);
    CHECK(ufont_resolve_font_slot(1, &slot) == 0 && slot == &U.font_slots[1]);
    CHECK(ufont_resolve_font_slot(0x32, &slot) == 0);
    CHECK(ufont_resolve_font_slot(0x33, &slot) == UFONT_ERR_BAD_FONT_OBJECT);
    return 0;
}

static int test_set_video_control_helper(void)
{
    mock_reset();
    CHECK(ufont_set_video_control(2) == 0);
    CHECK(out8_count == 1 && last_out8_value == 1 && last_out8_port == 0x3BF);
    CHECK(ufont_set_video_control(1) == 0 && last_out8_value == 1);
    CHECK(ufont_set_video_control(3) == 0 && last_out8_value == 3);
    return 0;
}

static int test_copy_and_slot_helpers(void)
{
    unsigned char raw[0x18];
    FarPtr dst = fp_of(raw);
    int slot;
    mock_reset();
    InitLibrary();
    CHECK(ufont_copy_font_record(0, dst) == 0);
    CHECK(memcmp(raw, &U.font_slots[0], 0x18) == 0);
    CHECK(ufont_copy_font_record(0x33, dst) == UFONT_ERR_BAD_FONT_OBJECT);
    CHECK(ufont_find_free_font_slot() == 1);
    for (int i = 1; i <= 0x32; i++) U.font_slots[i].slot = i;
    CHECK(ufont_find_free_font_slot() == UFONT_ERR_NO_FONT_SLOT);
    for (int i = 1; i <= 0x32; i++) U.font_slots[i].slot = 0xFFFF;

    /* Register a block and check template copy and fixed advance. */
    {
        TMemHandle h;
        mem_wr16(fp_of(fake_font_mem), 0x32, 0x11);
        h.ofs = (uint16_t)FP_OFF(fake_font_mem);
        h.seg = (uint16_t)FP_SEG(fake_font_mem);
        slot = ufont_register_font(h);
        CHECK(slot == 1);
        CHECK(U.font_slots[1].slot == 1);
        CHECK(U.font_slots[1].fixed_advance == 0x11);
        CHECK(U.font_slots[1].color_fg == 0x000F);
        CHECK(U.font_slots[1].layout_flags == 4);
        CHECK(ufont_clone_font_slot(1) == 2);
        CHECK(U.font_slots[2].slot == 2);
        CHECK(U.font_slots[2].color_fg == 0x000F);
        CHECK(ufont_unregister_font(1) == 0 && U.font_slots[1].slot == 0xFFFF);
        CHECK(ufont_unregister_font(0x33) == UFONT_ERR_BAD_FONT_OBJECT);
    }
    return 0;
}

static int test_check_ems_driver(void)
{
    mock_reset();
    CHECK(ufont_check_ems_driver() == 0);
    CHECK(memcmp(U.ems_signature, "EMMXXXX0", 8) == 0);
    ems_vector_page[0x0A] = 'X';
    CHECK(ufont_check_ems_driver() == UFONT_ERR_NO_EMS_DRIVER);
    return 0;
}

static int test_memory_alloc_helpers(void)
{
    TMemHandle h;
    FarPtr out;
    mock_reset();
    InitLibrary();
    mock_ems_pages = 4;
    CHECK(ufont_get_available_memory(0) == (4UL << 14));
    mock_dos_largest_paras = 0x100;
    CHECK(ufont_get_available_memory(1) == (0x100UL << 4));
    CHECK(ufont_get_available_memory(2) == UFONT_ERR_INVALID_MEM_MODE);

    /* EMS allocate, lock, free. */
    CHECK(ufont_allocate_block(0x4000UL, &h, 0) == 0);
    CHECK(h.seg == 0 && h.ofs == mock_ems_handle);
    mock_ems_map_handle_pages = 1;
    CHECK(ufont_lock_block(h, &out) == 0);
    CHECK(out.off == 0 && out.seg == (uint16_t)FP_SEG(fake_font_mem));
    CHECK(ufont_free_block(h) == 0);
    mock_ems_alloc_fail = 1;
    CHECK(ufont_allocate_block(0x4000UL, &h, 0) == UFONT_ERR_EMS_STATUS);
    mock_ems_alloc_fail = 0;
    mock_ems_fail_status = 0x8A;
    CHECK(ufont_get_available_memory(0) == UFONT_ERR_EMS_STATUS);
    mock_ems_fail_status = 0;

    /* DOS allocate, lock, free. */
    CHECK(ufont_allocate_block(0x20UL, &h, 1) == 0);
    CHECK(h.ofs == 0 && h.seg == (uint16_t)FP_SEG(fake_font_mem));
    CHECK(ufont_lock_block(h, &out) == 0 && out.seg == h.seg && out.off == 0);
    CHECK(ufont_free_block(h) == 0);
    mock_dos_alloc_fail = 1;
    CHECK(ufont_allocate_block(0x20UL, &h, 1) == UFONT_ERR_OUT_OF_MEMORY);
    CHECK(ufont_allocate_block(0x100000UL, &h, 1) == UFONT_ERR_OUT_OF_MEMORY);
    CHECK(ufont_allocate_block(0x20UL, &h, 2) == UFONT_ERR_INVALID_MEM_MODE);
    return 0;
}

static int test_calc_and_load_font_data(void)
{
    TMemHandle h;
    FarPtr out;
    char name[4] = {1, 'F', 0, 0};
    FarPtr fn = fp_of(name);

    mock_reset();
    InitLibrary();
    setup_minimal_font_file();

    CHECK(ufont_calc_font_file_size(fn) == 0x457);
    mock_open_fail = 1;
    CHECK(ufont_calc_font_file_size(fn) == -1);
    mock_open_fail = 0;
    mock_read_fail = 1;
    CHECK(ufont_calc_font_file_size(fn) == UFONT_ERR_FILE_READ);
    mock_read_fail = 0;

    h.ofs = 0; h.seg = 0;
    memset(fake_font_mem, 0, sizeof(fake_font_mem));
    mock_file_pos = 0;
    CHECK(ufont_load_font_data(h, fn) == 0);
    CHECK(mem_rd16(fp_of(fake_font_mem), 0x24) == 0);
    CHECK(mem_rd16(fp_of(fake_font_mem), 0x26) == 0);
    CHECK(mem_rd16(fp_of(fake_font_mem), 0x54) == 8);
    CHECK(mem_rd16(fp_of(fake_font_mem), 0x50) == 1);
    CHECK(mem_rd8(fp_of(fake_font_mem), 0x456) == 0xAA);

    mock_open_fail = 1;
    CHECK(ufont_load_font_data(h, fn) == -1);
    mock_open_fail = 0;
    mock_read_fail = 1;
    CHECK(ufont_load_font_data(h, fn) == UFONT_ERR_READ_ROW);
    mock_read_fail = 0;
    return 0;
}

/* ------------------------------------------------------------------------- */
/* Public API tests                                                           */
/* ------------------------------------------------------------------------- */
static int test_init_and_mode_queries(void)
{
    mock_reset();
    InitLibrary();
    CHECK(U.current_mode == 0xFFFF);
    CHECK(U.font_slots[0].layout_flags == 4);
    CHECK(U.font_slots[1].slot == 0xFFFF && U.font_slots[0x32].slot == 0xFFFF);
    CHECK(U.mode_table[0].video_mode == 0x04);
    CHECK(U.mode_table[0].width == 0x140 && U.mode_table[0].height == 0xC8);
    CHECK(U.mode_table[8].video_mode == 0x13);
    CHECK(U.mode_table[0x15].video_mode == 0x1D);
    CHECK(memcmp(U.ems_signature, "EMMXXXX0", 8) == 0);
    CHECK(U.color_table[0] == 0 && U.color_table[3] == 0xFF);
    CHECK(U.crtc_table_a[0] == 0x35 && U.crtc_table_b[0] == 0x61);
    CHECK(U.scale_x == 1 && U.scale_y == 1 && U.aspect_active == 0);
    CHECK(GetCurrentMode() == UFONT_ERR_INVALID_MODE);
    CHECK(Initialize(0x15) == 0 && U.current_mode == 0x15);
    CHECK(GetCurrentMode() == 0x15);
    CHECK(Initialize(0x16) == UFONT_ERR_INVALID_MODE);
    return 0;
}

static int test_display_and_page(void)
{
    mock_reset();
    InitLibrary();
    CHECK(SetDisplayMode(1) == UFONT_ERR_INVALID_MODE);
    CHECK(Initialize(0) == 0);
    mock_video_mode = 0x04;
    CHECK(SetDisplayMode(1) == 0);
    CHECK(U.display_active == 1);
    CHECK(mock_video_mode == 0x04);
    mock_video_mode = 0x00;
    CHECK(SetDisplayMode(1) == 0 && mock_video_mode == 0x04);
    CHECK(SetDisplayMode(0) == 0 && U.display_active == 0 && mock_video_mode == 0x03);
    CHECK(SetDisplayMode(2) == UFONT_ERR_INVALID_ARG);
    CHECK(Initialize(9) == 0);
    hw_mem_enabled = 1;
    CHECK(SetDisplayMode(1) == 0 && last_out8_port == 0x03B8 && last_out8_value == 0x0A);
    CHECK(SetDisplayMode(0) == 0 && last_out8_port == 0x03B8 && last_out8_value == 0x28);
    hw_mem_enabled = 0;

    CHECK(Initialize(2) == 0);
    CHECK(SetPage(8) == 0 && U.current_page == 8);
    CHECK(SetPage(9) == UFONT_ERR_INVALID_PAGE);
    return 0;
}

static int test_version_string(void)
{
    char buf[8];
    FarPtr p = fp_of(buf);
    mock_reset();
    memset(buf, 0x55, sizeof(buf));
    CHECK(GetVersionString(p) == 0);
    CHECK(memcmp(buf, "1.01\0", 5) == 0);
    return 0;
}

static int test_font_slots_and_setters(void)
{
    unsigned char raw[0x18];
    int slot;
    TSlotRec *rec;
    mock_reset();
    InitLibrary();
    CHECK(GetActiveFont() == UFONT_ERR_BAD_FONT_OBJECT);
    CHECK(SelectFont(0x33) == UFONT_ERR_BAD_FONT_OBJECT);
    U.font_slots[1].slot = 1;
    CHECK(SelectFont(1) == 0 && U.active_font_handle == 1);
    CHECK(GetActiveFont() == 1);
    U.font_slots[2].slot = 5;
    CHECK(SelectFont(2) == UFONT_ERR_BAD_FONT_OBJECT);
    rec = &U.font_slots[1];
    CHECK(SetFontColors(0x1234, 0x5678) == 0);
    CHECK(rec->color_fg == 0x1234 && rec->color_bg == 0x5678);
    CHECK(SetFontStyle(0x1234, 0x000F) == 0);
    CHECK(rec->alignment_flags == 0x341F);
    CHECK(SetFontLayoutFlags(0x0C) == 0 && rec->layout_flags == 0x0C);
    CHECK(SetFontFlags(0x21) == 0 && rec->flags == 0x21);
    CHECK(SetFontFixedAdvance(9) == 0 && rec->fixed_advance == 9);
    CHECK(SetFontSpacing(3) == 0 && rec->spacing == 3);
    CHECK(SetFontYAdjust(2) == 0 && rec->y_adjust == 2);
    CHECK(SetFontRenderMode(2) == 0 && rec->style == 2);
    CHECK(SetFontScale(2, 3) == 0);
    CHECK(U.scale_x == 2 && U.scale_y == 3 && U.aspect_active == 1);
    CHECK(SetFontScale(1, 1) == 0 && U.aspect_active == 0);
    CHECK(ufont_copy_font_record(1, fp_of(raw)) == 0);
    CHECK(memcmp(raw, rec, 0x18) == 0);
    (void)slot;
    return 0;
}

static int test_create_builtin_and_unload(void)
{
    int slot;
    int slot2;
    mock_reset();
    InitLibrary();
    slot = CreateBuiltinFont(1, 3);
    CHECK(slot == 1);
    CHECK(U.font_slots[1].slot == 1);
    CHECK(U.font_slots[1].mem_seg == (uint16_t)FP_SEG(fake_font_mem));
    CHECK(U.font_slots[1].fixed_advance == 8);
    CHECK(mem_rd16(fp_of(fake_font_mem), 0x24) == 0);
    CHECK(mem_rd16(fp_of(fake_font_mem), 0x26) == 0x7F);
    CHECK(mem_rd16(fp_of(fake_font_mem), 0x52) == 8);
    slot2 = CreateBuiltinFont(0, 2);
    CHECK(slot2 == 2);
    CHECK(mem_rd16(fp_of(fake_font_mem), 0x26) == 0xFF);
    CHECK(mem_rd16(fp_of(fake_font_mem), 0x52) == 0x0E);
    CHECK(UnloadFont(1) == 0);
    CHECK(U.font_slots[1].slot == 0xFFFF);
    CHECK(UnloadFont(0x33) == UFONT_ERR_BAD_FONT_OBJECT);
    U.font_slots[2].slot = 5;
    CHECK(UnloadFont(2) == UFONT_ERR_BAD_FONT_OBJECT);
    return 0;
}

static int test_loadfont(void)
{
    char name[4] = {1, 'F', 0, 0};
    FarPtr fn = fp_of(name);
    int slot;
    mock_reset();
    InitLibrary();
    setup_minimal_font_file();
    mock_ems_pages = 2;
    slot = LoadFont(0, fn);
    CHECK(slot == 1);
    CHECK(U.font_slots[1].slot == 1);
    CHECK(U.font_slots[1].fixed_advance == 8);

    mock_open_fail = 1;
    CHECK(LoadFont(0, fn) == -1);
    mock_open_fail = 0;
    mock_ems_pages = 0;
    CHECK(LoadFont(0, fn) == UFONT_ERR_EMS_NO_PAGES);
    return 0;
}

static int test_install_drivers(void)
{
    mock_reset();
    InitLibrary();
    InstallDrivers();
    CHECK(U.drivers_installed == 1);
    CHECK(U.mode_table[0].callback_ofs == 0x191E);
    CHECK(U.mode_table[1].callback_ofs == 0x1CDE);
    CHECK(U.mode_table[2].callback_ofs == 0x1F7C);
    CHECK(U.mode_table[8].callback_ofs == 0x224E);
    CHECK(U.mode_table[9].callback_ofs == 0x2416);
    CHECK(U.mode_table[0x0B].callback_ofs == 0x26FD);
    CHECK(U.mode_table[0x10].callback_ofs == 0x2A29);
    CHECK(U.mode_table[0x13].callback_ofs == 0x2CD7);
    CHECK(U.mode_table[0x15].callback_ofs == 0x2CD7);
    CHECK(U.mode_table[0].callback_seg == 0x251C);
    return 0;
}

static int buffer_has_nonzero(const unsigned char *buf, int len)
{
    int i;
    for (i = 0; i < len; i++)
        if (buf[i] != 0)
            return 1;
    return 0;
}

static int test_draw_glyph_and_string(void)
{
    int slot;
    int i;
    unsigned char pstr[4] = {2, 'A', 'B', 0};
    FarPtr sp = fp_of(pstr);
    mock_reset();
    InitLibrary();
    InstallDrivers();
    CHECK(DrawGlyph('A', 10, 20) == UFONT_ERR_BAD_FONT_OBJECT);
    slot = CreateBuiltinFont(1, 3);
    CHECK(slot == 1);
    CHECK(SelectFont(1) == 0);
    CHECK(Initialize(0) == 0);
    CHECK(SetFontColors(0x12, 0x34) == 0);
    CHECK(SetFontFlags(0x21) == 0);
    CHECK(SetFontRenderMode(2) == 0);
    /* The built-in 8x8 ROM font uses F000:FA6E and an 8-byte glyph stride. */
    for (i = 0; i < 8; i++) {
        fake_f000[0xFA6E + 'A' * 8 + i] = 0xFF;
        fake_f000[0xFA6E + 'B' * 8 + i] = 0xAA;
    }
    hw_mem_enabled = 1;
    memset(fake_b800, 0, sizeof(fake_b800));
    CHECK(DrawGlyph('A', 10, 20) == 0);
    CHECK(buffer_has_nonzero(fake_b800, (int)sizeof(fake_b800)));

    memset(fake_b800, 0, sizeof(fake_b800));
    CHECK(DrawString(sp, 10, 20) == 0);
    CHECK(buffer_has_nonzero(fake_b800, (int)sizeof(fake_b800)));

    /* Empty string returns without drawing. */
    pstr[0] = 0;
    memset(fake_b800, 0, sizeof(fake_b800));
    CHECK(DrawString(sp, 0, 0) == 0);
    CHECK(!buffer_has_nonzero(fake_b800, (int)sizeof(fake_b800)));
    /* Vertical layout advances Y instead of X. */
    pstr[0] = 2; pstr[1] = 'A'; pstr[2] = 'B';
    CHECK(SetFontLayoutFlags(8) == 0);
    memset(fake_b800, 0, sizeof(fake_b800));
    CHECK(DrawString(sp, 10, 20) == 0);
    CHECK(buffer_has_nonzero(fake_b800, (int)sizeof(fake_b800)));

    /* Exercise every mode callback with a real glyph context. */
    {
        static const uint16_t modes[] = {0, 1, 2, 8, 9, 0x0B, 0x10, 0x13};
        size_t mi;
        for (mi = 0; mi < sizeof(modes) / sizeof(modes[0]); mi++) {
            CHECK(Initialize(modes[mi]) == 0);
            CHECK(DrawGlyph('A', 10, 20) == 0);
        }
    }
    hw_mem_enabled = 0;
    return 0;
}

int main(void)
{
    RUN_TEST(test_table_helpers);
    RUN_TEST(test_arithmetic_helpers);
    RUN_TEST(test_memory_helpers);
    RUN_TEST(test_copy_pascal_name);
    RUN_TEST(test_resolver_helpers);
    RUN_TEST(test_set_video_control_helper);
    RUN_TEST(test_copy_and_slot_helpers);
    RUN_TEST(test_check_ems_driver);
    RUN_TEST(test_memory_alloc_helpers);
    RUN_TEST(test_calc_and_load_font_data);
    RUN_TEST(test_init_and_mode_queries);
    RUN_TEST(test_display_and_page);
    RUN_TEST(test_version_string);
    RUN_TEST(test_font_slots_and_setters);
    RUN_TEST(test_create_builtin_and_unload);
    RUN_TEST(test_loadfont);
    RUN_TEST(test_install_drivers);
    RUN_TEST(test_draw_glyph_and_string);

    printf("ufont unit tests: %d run, %d failed\n", tests_run, failures);
    return failures ? 1 : 0;
}
