#include "pia8255.h"
#include <string.h>

CPia8255::CPia8255()
{
  Reset();
}

void CPia8255::Reset()
{
  m_PortA = 0;
  m_PortB = 0xFF;
  m_PortC = 0xFF;
  m_Control = 0;
  m_bShift = true;
  m_bCtrl = false;
  m_bRept = false;
  m_nGfxMode = 0;
  m_nCss = 0;
  ClearKeyboard();
}

void CPia8255::ClearKeyboard()
{
  for (int i = 0; i < 10; i++)
  {
    m_KeyMatrix[i] = 0x00;
  }
}

static bool GetMatrixPosition(uint8_t ch, int &row, int &bit)
{
  switch (ch)
  {
  // --- RIJ 0 ---
  case '3':
    row = 0;
    bit = 1;
    return true;
  case '-':
    row = 0;
    bit = 2;
    return true;
  case 'G':
    row = 0;
    bit = 3;
    return true;
  case 'Q':
    row = 0;
    bit = 4;
    return true;
  case 0x1B:
    row = 0;
    bit = 5;
    return true; // ESC

  // --- RIJ 1 ---
  case '2':
    row = 1;
    bit = 1;
    return true;
  case ',':
    row = 1;
    bit = 2;
    return true;
  case 'F':
    row = 1;
    bit = 3;
    return true;
  case 'P':
    row = 1;
    bit = 4;
    return true;
  case 'Z':
    row = 1;
    bit = 5;
    return true;

  // --- RIJ 2 ---
  // case pijltje
  // case 83: row = 2; bit = 0; return true;
  case 0x01:
    row = 2;
    bit = 0;
    return true;
  case '1':
    row = 2;
    bit = 1;
    return true;
  case ';':
    row = 2;
    bit = 2;
    return true;
  case 'E':
    row = 2;
    bit = 3;
    return true;
  case 'O':
    row = 2;
    bit = 4;
    return true;
  case 'Y':
    row = 2;
    bit = 5;
    return true;

  // --- RIJ 3 ---
  // case pijltje
  case 0x02:
    row = 3;
    bit = 0;
    return true;
  case '0':
    row = 3;
    bit = 1;
    return true;
  case ':':
    row = 3;
    bit = 2;
    return true; // dubbele punt (met shift '*')
  case 'D':
    row = 3;
    bit = 3;
    return true;
  case 'N':
    row = 3;
    bit = 4;
    return true;
  case 'X':
    row = 3;
    bit = 5;
    return true;

  // --- RIJ 4 ---
  case 0x03:
    row = 4;
    bit = 0;
    return true; // LOCK
  case 0x08:
    row = 4;
    bit = 1;
    return true; // DELETE / BS
  case '9':
    row = 4;
    bit = 2;
    return true;
  case 'C':
    row = 4;
    bit = 3;
    return true;
  case 'M':
    row = 4;
    bit = 4;
    return true;
  case 'W':
    row = 4;
    bit = 5;
    return true;

  // --- RIJ 5 ---
  // case 0x01: row = 5; bit = 0; return true; // UP
  case 0x09:
    row = 5;
    bit = 1;
    return true; // COPY / TAB
  case '8':
    row = 5;
    bit = 2;
    return true;
  case 'B':
    row = 5;
    bit = 3;
    return true;
  case 'L':
    row = 5;
    bit = 4;
    return true;
  case 'V':
    row = 5;
    bit = 5;
    return true;

  // --- RIJ 6 ---
  case ']':
    row = 6;
    bit = 0;
    return true;
  case '\r':
    row = 6;
    bit = 1;
    return true; // RETURN
  case '7':
    row = 6;
    bit = 2;
    return true;
  case 'A':
    row = 6;
    bit = 3;
    return true;
  case 'K':
    row = 6;
    bit = 4;
    return true;
  case 'U':
    row = 6;
    bit = 5;
    return true;

  // --- RIJ 7 ---
  case '\\':
    row = 7;
    bit = 0;
    return true;
  case '6':
    row = 7;
    bit = 2;
    return true;
  case '@':
    row = 7;
    bit = 3;
    return true;
  case 'J':
    row = 7;
    bit = 4;
    return true;
  case 'T':
    row = 7;
    bit = 5;
    return true;

  // --- RIJ 8 ---
  case '[':
    row = 8;
    bit = 0;
    return true;
  case '5':
    row = 8;
    bit = 2;
    return true;
  case '/':
    row = 8;
    bit = 3;
    return true;
  case 'I':
    row = 8;
    bit = 4;
    return true;
  case 'S':
    row = 8;
    bit = 5;
    return true;

  // --- RIJ 9 ---
  case ' ':
    row = 9;
    bit = 0;
    return true; // SPACE
  case '4':
    row = 9;
    bit = 2;
    return true;
  case '.':
    row = 9;
    bit = 3;
    return true;
  case 'H':
    row = 9;
    bit = 4;
    return true;
  case 'R':
    row = 9;
    bit = 5;
    return true;

  default:
    return false;
  }
}

void CPia8255::KeyDown(uint8_t scancode)
{
  int row = -1, bit = -1;
  if (GetMatrixPosition(scancode, row, bit))
  {
    m_KeyMatrix[row] |= (1 << bit);
  }
}

void CPia8255::KeyUp(uint8_t scancode)
{
  int row = -1, bit = -1;
  if (GetMatrixPosition(scancode, row, bit))
  {
    m_KeyMatrix[row] &= ~(1 << bit);
  }
}

/*
void CPia8255::Write(uint16_t addr, uint8_t val)
{
  switch (addr & 0x03)
  {
  case 0: // $B000 - Port A
    m_PortA = val;
    m_nGfxMode = (val >> 4) & 0x0F;
    break;

  case 1: // $B001 - Port B
    m_PortB = val;
    break;

  case 2: // $B002 - Port C
    m_PortC = val;
    m_nCss = (val & 0x08) ? 2 : 0;
    break;

  case 3: // $B003 - Control
    m_Control = val;
    break;
  }
}
*/
void CPia8255::Write(uint16_t addr, uint8_t val)
{
  switch (addr & 0x03)
  {
  case 0: // $B000 - Port A
    m_PortA = val;
    m_nGfxMode = (val >> 4) & 0x0F;
    break;

  case 1: // $B001 - Port B
    m_PortB = val;
    break;

  case 2: // $B002 - Port C
    m_PortC = val;
    // PC3 = CSS (Color Set Select)
    // ATOMULATOR: CSS wordt als VDG-indexbit 0 of 2 doorgegeven.
    m_nCss = (val & 0x08) ? 2 : 0;
    break;

  case 3: // $B003 - Control Register
    m_Control = val;

    // 8255 Bit Set/Reset modus (actief wanneer bit 7 == 0)
    if ((val & 0x80) == 0)
    {
      uint8_t bitNum = (val >> 1) & 0x07; // Welke bit van Port C (0..7)
      uint8_t bitVal = val & 0x01;        // 1 = Set, 0 = Reset

      if (bitVal)
      {
        m_PortC |= (1 << bitNum);
      }
      else
      {
        m_PortC &= ~(1 << bitNum);
      }

      // Als PC3 (CSS) via Set/Reset gemanipuleerd wordt:
      if (bitNum == 3)
      {
        m_nCss = bitVal ? 2 : 0; // ATOMULATOR CSS-waarde: 0 of 2
      }
    }
    break;
  }
}

uint8_t CPia8255::Read(uint16_t addr)
{
  switch (addr & 0x03)
  {
  case 0: // $B000 - Port A
    return m_PortA;

  case 1: // $B001 - Port B (PB0..PB5 = Matrix, PB6 = CTRL, PB7 = SHIFT)
  {
    uint8_t row = m_PortA & 0x0F;
    uint8_t val = 0xFF; // Standaard pull-up HOOG

    // Matrixlijnen PB0..PB5
    if (row < 10)
    {
      val &= ~(m_KeyMatrix[row] & 0x3F);
    }

    // PB6 = CTRL (Active LOW via R23)
    if (m_bCtrl)
      val &= ~0x40;
    else
      val |= 0x40;

    // PB7 = SHIFT (Active LOW via R24) -> DIT IS DE ECHTE SHIFT LIJN OP PORT B!
    if (m_bShift)
      val &= ~0x80;
    else
      val |= 0x80;

    return val;
  }

  case 2: // $B002 - Port C (PC3 = CSS, PC6 = REPT)
  {
    // Begin met de actuele waarde van m_PortC (zodat o.a. PC3 / CSS intact blijft)
    uint8_t val = m_PortC;

    // PC6 = REPT (Active LOW via R25)
    if (m_bRept)
      val &= ~0x40; // Toets ingedrukt -> bit 6 LAAG (0)
    else
      val |= 0x40;  // Toets los -> bit 6 HOOG (1 via pull-up)

    return val;
  }

  case 3: // $B003
    return m_Control;
  }
  return 0xFF;
}