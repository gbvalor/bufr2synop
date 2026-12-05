/*
 * Unit tests for the cloud, visibility and weather descriptors (bufr2tac_x20.c).
 */
#include "bufr2tac.h"
#include "unit.h"

/*
 * hshs, code table 1677: 00-50 in steps of 30 m up to 1500 m, 51-55 not used,
 * 56-80 in steps of 300 m from 1800 to 9000 m, 81-88 in steps of 1500 m from
 * 10500 to 21000 m and 89 more than 21000 m. A value between two heights of
 * the table is coded with the lower one (Note to the table).
 */
static void test_m_to_hh(void)
{
  char b[8];

  CHECK_STR(m_to_hh(b, sizeof(b), 20.0), "00", "less than 30 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 600.0), "20", "600 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 1500.0), "50", "1500 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 1700.0), "50", "1700 m, not 51-55");
  CHECK_STR(m_to_hh(b, sizeof(b), 1800.0), "56", "1800 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 9000.0), "80", "9000 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 10000.0), "80", "10000 m, lower height is 9000 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 10500.0), "81", "10500 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 12000.0), "82", "12000 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 13000.0), "82", "13000 m, lower height is 12000 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 21000.0), "88", "21000 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 22000.0), "89", "more than 21000 m");
}

/*
 * H'H' (section 4, N'C'H'H'Ct): altitude of the upper surface of clouds below
 * the station level in hundreds of meters, 99 = 9900 m or more. 0 20 014 is
 * already the altitude above mean sea level.
 */
static void test_m_to_H1H1(void)
{
  char b[8];

  CHECK_STR(m_to_H1H1(b, sizeof(b), 30.0), "00", "30 m");
  CHECK_STR(m_to_H1H1(b, sizeof(b), 700.0), "07", "700 m, not 23 of code table 1677");
  CHECK_STR(m_to_H1H1(b, sizeof(b), 740.0), "07", "740 m rounded to 700 m");
  CHECK_STR(m_to_H1H1(b, sizeof(b), 750.0), "08", "750 m rounded to 800 m");
  CHECK_STR(m_to_H1H1(b, sizeof(b), 2500.0), "25", "2500 m");
  CHECK_STR(m_to_H1H1(b, sizeof(b), 9900.0), "99", "9900 m");
  CHECK_STR(m_to_H1H1(b, sizeof(b), 12000.0), "99", "more than 9900 m");
}

int main(void)
{
  test_m_to_hh();
  test_m_to_H1H1();
  return unit_result();
}
