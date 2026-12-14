#include "test.h"
#include "vescbms.h"

class VescEncTest: public UnitTest
{
   public:
      VescEncTest(const std::list<VoidFunction>* cases): UnitTest(cases) {}
};

static uint32_t Float32Auto(float f)
{
   uint8_t b[4];
   int i = 0;
   VescBms::PutFloat32Auto(b, i, f);
   ASSERT(i == 4);
   return (uint32_t)b[0] << 24 | b[1] << 16 | b[2] << 8 | b[3];
}

static void TestFloat32Auto()
{
   //Same layout as IEEE 754 for normal numbers
   ASSERT(Float32Auto(0) == 0);
   ASSERT(Float32Auto(1.0f) == 0x3F800000);
   ASSERT(Float32Auto(-2.5f) == 0xC0200000);
   ASSERT(Float32Auto(123.456f) == 0x42F6E979);
}

static void TestFloat16()
{
   uint8_t b[4];
   int i = 0;
   VescBms::PutFloat16(b, i, 3.3f, 1e3f);
   VescBms::PutFloat16(b, i, -0.0051f, 1e3f);
   ASSERT(i == 4);
   ASSERT(b[0] == 0x0C && b[1] == 0xE4);
   ASSERT(b[2] == 0xFF && b[3] == 0xFB); //-5, rounded to nearest
}

REGISTER_TEST(VescEncTest, TestFloat32Auto, TestFloat16);
