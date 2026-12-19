/*
 * UMEM.C -- high-level C implementation of original UMEM module.
 *
 * The original module is the small low-level DOS helper linked into The
 * Oregon Trail at image base 0x1ce10 (0x94 bytes).  It was built with Turbo
 * C 2.01 using the Pascal calling convention and linked into the game's
 * Turbo Pascal 5.0 UMEM unit:
 *
 *   0x0000 GetInterruptVector(uint8_t IntNo, void far *Vector)
 *   0x0018 SetInterruptVector(uint8_t IntNo, void far *Vector)
 *   0x002B ResolveFilePath(void far *FileName, void far *SearchPath)
 *
 * ResolveFilePath returns a Turbo Pascal string through the hidden result
 * pointer that the caller places at [bp+0x0e].  It first checks FileName as
 * written, then tokenises SearchPath on ';' and checks "<prefix>\FileName"
 * for each prefix.  A candidate is accepted only when DOS INT 21h/43h
 * succeeds and the returned attribute word does not have the directory or
 * volume-label bits (0x18) set.
 *
 * Linked build (Turbo Pascal 5.0 + Turbo C 2.01):
 *
 *   TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB \
 *       -c UMEM.C
 *   TPC UMEM.PAS
 */

#include <dos.h>

typedef unsigned char uint8_t;
typedef unsigned short uint16_t;

/*
 * GetInterruptVector
 *
 * 0x0000: query the real-mode interrupt vector for IntNo (DOS INT 21h/35h)
 * and store its offset followed by its segment at *Vector.
 */
void GetInterruptVector(uint8_t IntNo, void far* Vector)
{
  uint16_t off;
  uint16_t seg;
  uint16_t far* out;

  out = (uint16_t far*)Vector;
  _AX = (uint16_t)(0x3500u | IntNo);
  geninterrupt(0x21);
  off = _BX;
  seg = _ES;
  out[0] = off;
  out[1] = seg;
}

/*
 * SetInterruptVector
 *
 * 0x0018: install Vector as the real-mode interrupt vector for IntNo
 * (DOS INT 21h/25h), restoring DS afterwards.
 */
void SetInterruptVector(uint8_t IntNo, void far* Vector)
{
  uint16_t saved_ds;
  uint16_t vseg;
  uint16_t voff;

  saved_ds = _DS;
  vseg = (uint16_t)FP_SEG(Vector);
  voff = (uint16_t)FP_OFF(Vector);
  _DS = vseg;
  _DX = voff;
  _AX = (uint16_t)(0x2500u | IntNo);
  geninterrupt(0x21);
  _DS = saved_ds;
}

/*
 * Query DOS file attributes for an ASCIZ path.
 *
 * Returns the carry flag from INT 21h/43h (non-zero on error) and writes the
 * attribute word from CX through attr.  DS/ES are preserved around the call,
 * matching the explicit push/pop done by the original routine.
 */
static uint8_t umem_get_file_attributes(uint8_t far* path, uint16_t* attr)
{
  uint16_t saved_ds;
  uint16_t saved_es;
  uint16_t flags;

  saved_ds = _DS;
  saved_es = _ES;
  _DS = (uint16_t)FP_SEG(path);
  _DX = (uint16_t)FP_OFF(path);
  _AX = 0x4300;
  geninterrupt(0x21);
  flags = _FLAGS;
  *attr = _CX;
  _DS = saved_ds;
  _ES = saved_es;
  return (uint8_t)(flags & 0x0001);
}

/*
 * ResolveFilePath
 *
 * 0x002B: return FileName when it exists as a file; otherwise scan the
 * semicolon-separated prefixes in SearchPath and return the first existing
 * "<prefix>\FileName".  Returns an empty Pascal string when nothing matches.
 *
 * The C arguments map to the original stack frame as:
 *   [bp+0x0e] hidden result string far pointer (pushed first by Turbo Pascal)
 *   [bp+0x0a] FileName far pointer (first declared parameter)
 *   [bp+0x06] SearchPath far pointer (second declared parameter)
 */
void ResolveFilePath(void far* FileName, void far* SearchPath)
{
  uint16_t far* result_slot;
  uint8_t far* result;
  uint8_t far* fn;
  uint8_t far* search;
  uint8_t far* di;
  uint8_t far* si;
  uint8_t far* end;
  uint16_t fnlen;
  uint16_t attr;
  uint16_t i;
  uint8_t al;
  uint8_t ah;

  result_slot = (uint16_t far*)MK_FP(_SS, (uint16_t)(_BP + 0x0e));
  result = (uint8_t far*)MK_FP(result_slot[1], result_slot[0]);
  fn = (uint8_t far*)FileName;
  search = (uint8_t far*)SearchPath;

  di = result + 1;
  si = search + 1;
  end = si + search[0];

  for (;;)
  {
    /* Append/replace the candidate suffix with FileName and terminate it. */
    fnlen = fn[0];
    for (i = 0; i < fnlen; i++)
    {
      *di = fn[1 + i];
      di++;
    }
    *di = 0;

    if (umem_get_file_attributes(result + 1, &attr) == 0 && (attr & 0x0018) == 0)
      break;

    di = result + 1;
    if (si == end)
      break;

    /* Copy the next SearchPath prefix up to ';' or the end of the string. */
    al = 0;
    for (;;)
    {
      ah = al;
      al = *si;
      si++;
      if (al == ';')
        break;
      *di = al;
      di++;
      if (si == end)
        break;
    }

    if (ah != ':' && ah != '\\')
    {
      *di = '\\';
      di++;
    }
  }

  result[0] = (uint8_t)((uint16_t)(FP_OFF(di) - FP_OFF(result)) - 1);
}
