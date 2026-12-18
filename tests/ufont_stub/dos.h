#ifndef UFONT_STUB_DOS_H
#define UFONT_STUB_DOS_H
#ifndef far
#define far
#endif
void *ufont_test_mk_fp(unsigned seg, unsigned off);
unsigned ufont_test_fp_seg(const void *p);
unsigned ufont_test_fp_off(const void *p);
unsigned char ufont_test_inportb(unsigned port);
void ufont_test_outportb(unsigned port, unsigned char v);
void ufont_test_outport(unsigned port, unsigned v);
#define MK_FP(seg, off) ufont_test_mk_fp((unsigned)(seg), (unsigned)(off))
#define FP_SEG(p) ufont_test_fp_seg((const void *)(p))
#define FP_OFF(p) ufont_test_fp_off((const void *)(p))
#define inportb(p) ufont_test_inportb((unsigned)(p))
#define outportb(p, v) ufont_test_outportb((unsigned)(p), (unsigned char)(v))
#define outport(p, v) ufont_test_outport((unsigned)(p), (unsigned)(v))
#endif
