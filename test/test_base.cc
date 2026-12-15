#include <string>

#include "../src/star_base.h"
#include "my_assert.h"

void test_process_buffer() {
  StarMethod method1{1, 1};
  std::u16string source1(u"12345678");
  std::u16string target1(u"1******8");
  StarBaseProcessBuffer((skchar_t*)source1.data(), source1.size(), &method1);
  MY_ASSERT_ON(source1.compare(target1) == 0);

  StarMethod method2{0, 0};
  std::u16string source2(u"12345678");
  std::u16string target2(u"********");
  StarBaseProcessBuffer((skchar_t*)source2.data(), source2.size(), &method2);
  MY_ASSERT_ON(source2.compare(target2) == 0);
}

void test_process_buffer_at() {
  StarMethod method1{1, 1, u'@'};
  std::u16string source1(u"12345678");
  std::u16string target1(u"1******8");
  StarBaseProcessBuffer((skchar_t*)source1.data(), source1.size(), &method1);
  MY_ASSERT_ON(source1.compare(target1) == 0);

  StarMethod method2{1, 1, u'@'};
  std::u16string source2(u"123456@1");
  std::u16string target2(u"1****6@1");
  StarBaseProcessBuffer((skchar_t*)source2.data(), source2.size(), &method2);
  MY_ASSERT_ON(source2.compare(target2) == 0);

  StarMethod method3{0, 0, u'@'};
  std::u16string source3(u"123456@1");
  std::u16string target3(u"******@1");
  StarBaseProcessBuffer((skchar_t*)source3.data(), source3.size(), &method3);
  MY_ASSERT_ON(source3.compare(target3) == 0);
}

void test_process_empty_buffer() {
  StarMethod method{1, 1};
  std::u16string source(u"");
  MY_ASSERT_ON(
      !StarBaseProcessBuffer((skchar_t*)source.data(), source.size(), &method));
  MY_ASSERT_ON(source.compare(u"") == 0);
}

void test_process_border_exceeds_length() {
  StarMethod method1{2, 2};
  std::u16string source1(u"a");
  std::u16string target1(u"*");
  MY_ASSERT_ON(
      StarBaseProcessBuffer((skchar_t*)source1.data(), source1.size(), &method1));
  MY_ASSERT_ON(source1.compare(target1) == 0);

  StarMethod method2{2, 2};
  std::u16string source2(u"ab");
  std::u16string target2(u"a*");
  MY_ASSERT_ON(
      StarBaseProcessBuffer((skchar_t*)source2.data(), source2.size(), &method2));
  MY_ASSERT_ON(source2.compare(target2) == 0);

  StarMethod method3{SIZE_MAX, SIZE_MAX};
  std::u16string source3(u"abcd");
  std::u16string target3(u"abc*");
  MY_ASSERT_ON(
      StarBaseProcessBuffer((skchar_t*)source3.data(), source3.size(), &method3));
  MY_ASSERT_ON(source3.compare(target3) == 0);

  StarMethod method4{0, SIZE_MAX};
  std::u16string source4(u"abcd");
  std::u16string target4(u"****");
  MY_ASSERT_ON(
      StarBaseProcessBuffer((skchar_t*)source4.data(), source4.size(), &method4));
  MY_ASSERT_ON(source4.compare(target4) == 0);
}

void test_partial_buffer_boundaries() {
  StarStatistics statistics = {0};
  StarMethod method{1, 1};
  std::u16string source1(u"12345");
  StarBaseStarPartialBuffer(&statistics, (skchar_t*)source1.data(), 2, 2,
                            &method);
  MY_ASSERT_ON(source1.compare(u"12345") == 0);
  MY_ASSERT_ON(statistics.process_count == 0);

  StarBaseStarPartialBuffer(&statistics, (skchar_t*)source1.data(), 0, 0,
                            &method);
  MY_ASSERT_ON(source1.compare(u"12345") == 0);
  MY_ASSERT_ON(statistics.process_count == 0);

  std::u16string source2(u"12345678");
  StarBaseStarPartialBuffer(&statistics, (skchar_t*)source2.data(), 2, 6,
                            &method);
  MY_ASSERT_ON(source2.compare(u"123**678") == 0);
  MY_ASSERT_ON(statistics.process_count == 1);
  MY_ASSERT_ON(statistics.character_total == 2);
}

void test_process_buffer_right_border_char_boundaries() {
  StarMethod method{0, 0, u'@'};

  std::u16string source1(u"@123");
  MY_ASSERT_ON(
      !StarBaseProcessBuffer((skchar_t*)source1.data(), source1.size(), &method));
  MY_ASSERT_ON(source1.compare(u"@123") == 0);

  std::u16string source2(u"123@");
  MY_ASSERT_ON(
      StarBaseProcessBuffer((skchar_t*)source2.data(), source2.size(), &method));
  MY_ASSERT_ON(source2.compare(u"***@") == 0);

  std::u16string source3(u"123@456@789");
  MY_ASSERT_ON(
      StarBaseProcessBuffer((skchar_t*)source3.data(), source3.size(), &method));
  MY_ASSERT_ON(source3.compare(u"*******@789") == 0);
}

int main(int argc, char* argv[]) {
  test_process_buffer();
  test_process_buffer_at();
  test_process_empty_buffer();
  test_process_border_exceeds_length();
  test_partial_buffer_boundaries();
  test_process_buffer_right_border_char_boundaries();

  return MY_ASSERT_RESULT();
}
