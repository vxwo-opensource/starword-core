#include <string>

#include "../src/star_text.h"
#include "my_assert.h"

const std::u16string word_phone(u"phone");
const std::u16string word_utf16_4bytes(u"𝄞𝄞𝄞𝄞𝄞");

void setupNormalEngine(StarText& engine) {
  StarTextAddWord(&engine, (skchar_t*)word_phone.data(), word_phone.size());
  StarTextAddWord(&engine, (skchar_t*)word_utf16_4bytes.data(), word_utf16_4bytes.size());
  StarTextFinishAdd(&engine);
}

void test_process_false22() {
  StarTextOptions options{false, 2, 2};
  StarText engine;
  StarTextInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"i am a phone");
  std::u16string target(u"i am a ph*ne");
  StarTextProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarTextDestroy(&engine);
}

void test_process_false20() {
  StarTextOptions options{false, 2, 0};
  StarText engine;
  StarTextInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"i am a phone");
  std::u16string target(u"i am a ph***");
  StarTextProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarTextDestroy(&engine);
}

void test_process_false02() {
  StarTextOptions options{false, 0, 2};
  StarText engine;
  StarTextInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"i am a phone");
  std::u16string target(u"i am a ***ne");
  StarTextProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarTextDestroy(&engine);
}

void test_process_true11() {
  StarTextOptions options{true, 1, 1};
  StarText engine;
  StarTextInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"i am a PhoNE");
  std::u16string target(u"i am a P***E");
  StarTextProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarTextDestroy(&engine);
}

void test_process_true00() {
  StarTextOptions options{true, 0, 0};
  StarText engine;
  StarTextInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"i am a PhoNE");
  std::u16string target(u"i am a *****");
  StarTextProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarTextDestroy(&engine);
}

void test_process_true21() {
  StarTextOptions options{true, 2, 1};
  StarText engine;
  StarTextInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"i am a PhoNE");
  std::u16string target(u"i am a Ph**E");
  StarTextProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarTextDestroy(&engine);
}

void test_ignore_true00() {
  StarTextOptions options{true, 0, 0};
  StarText engine;
  StarTextInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"i am a mobile");
  std::u16string target(u"i am a mobile");
  StarTextProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarTextDestroy(&engine);
}

void test_process_utf16_4bytes_middle_fasle00() {
  StarTextOptions options{false, 0, 0};
  StarText engine;
  StarTextInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"before 𝄞𝄞𝄞𝄞𝄞 after");
  std::u16string target(u"before ********** after");
  StarTextProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarTextDestroy(&engine);
}

void test_process_utf16_4bytes_before_fasle10() {
  StarTextOptions options{false, 1, 0};
  StarText engine;
  StarTextInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"𝄞𝄞𝄞𝄞𝄞 after");
  std::u16string target(u"𝄞******** after");
  StarTextProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarTextDestroy(&engine);
}

void test_process_utf16_4bytes_after_fasle01() {
  StarTextOptions options{false, 0, 1};
  StarText engine;
  StarTextInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"before 𝄞𝄞𝄞𝄞𝄞");
  std::u16string target(u"before ********𝄞");
  StarTextProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarTextDestroy(&engine);
}

void test_process_utf16_4bytes_before_fasle20() {
  StarTextOptions options{false, 2, 0};
  StarText engine;
  StarTextInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"𝄞𝄞𝄞𝄞𝄞 after");
  std::u16string target(u"𝄞******** after");
  StarTextProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarTextDestroy(&engine);
}

void test_process_utf16_4bytes_after_fasle02() {
  StarTextOptions options{false, 0, 2};
  StarText engine;
  StarTextInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"before 𝄞𝄞𝄞𝄞𝄞");
  std::u16string target(u"before ********𝄞");
  StarTextProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarTextDestroy(&engine);
}

void test_skip_length_sample() {
  StarTextOptions options{false, 0, 0};
  StarText engine;
  StarTextInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source1(u"phonphonphone");
  std::u16string target1(u"phonphon*****");
  StarTextProcessBuffer(&engine, (skchar_t*)source1.data(), source1.size());
  MY_ASSERT_ON(source1.compare(target1) == 0);

  std::u16string source2(u"ppphone");
  std::u16string target2(u"pp*****");
  StarTextProcessBuffer(&engine, (skchar_t*)source2.data(), source2.size());
  MY_ASSERT_ON(source2.compare(target2) == 0);

  std::u16string source3(u"phphphone");
  std::u16string target3(u"phph*****");
  StarTextProcessBuffer(&engine, (skchar_t*)source3.data(), source3.size());
  MY_ASSERT_ON(source3.compare(target3) == 0);
  StarTextDestroy(&engine);
}

void test_skip_length_complex() {
  const std::u16string word_short1(u"def");
  const std::u16string word_short2(u"abcd");
  const std::u16string word_long(u"abcdefg");

  StarTextOptions options{false, 0, 0};
  StarText engine;
  StarTextInit(&engine, &options);
  StarTextAddWord(&engine, (skchar_t*)word_short1.data(), word_short1.size());
  StarTextAddWord(&engine, (skchar_t*)word_short2.data(), word_short2.size());
  StarTextAddWord(&engine, (skchar_t*)word_long.data(), word_long.size());
  StarTextFinishAdd(&engine);

  std::u16string source1(u"aabcdefgg");
  std::u16string target1(u"a*******g");
  StarTextProcessBuffer(&engine, (skchar_t*)source1.data(), source1.size());
  MY_ASSERT_ON(source1.compare(target1) == 0);

  std::u16string source2(u"abcdeffdefabcggabcgg");
  std::u16string target2(u"****eff***abcggabcgg");
  StarTextProcessBuffer(&engine, (skchar_t*)source2.data(), source2.size());
  MY_ASSERT_ON(source2.compare(target2) == 0);
  StarTextDestroy(&engine);
}

void test_wide_root() {
  StarTextOptions options{true, 0, 0};
  StarText engine;
  StarTextInit(&engine, &options);

  std::u16string source;
  for (int i = 0; i < 20; i++) {
    std::u16string word(1, static_cast<char16_t>('A' + i));
    StarTextAddWord(&engine, (skchar_t*)word.data(), word.size());
    source += static_cast<char16_t>('a' + i);
  }
  for (int i = 0; i < 20; i++) {
    skchar_t ch = static_cast<skchar_t>(0x0100 + i);
    StarTextAddWord(&engine, &ch, 1);
    source += static_cast<char16_t>(ch);
  }
  StarTextFinishAdd(&engine);

  std::u16string target(source.size(), u'*');
  StarTextProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarTextDestroy(&engine);
}

int main(int argc, char* argv[]) {
  test_process_false22();
  test_process_false20();
  test_process_false02();
  test_process_true11();
  test_process_true00();
  test_process_true21();
  test_ignore_true00();

  test_process_utf16_4bytes_middle_fasle00();
  test_process_utf16_4bytes_before_fasle10();
  test_process_utf16_4bytes_after_fasle01();
  test_process_utf16_4bytes_before_fasle20();
  test_process_utf16_4bytes_after_fasle02();

  test_skip_length_sample();
  test_skip_length_complex();
  test_wide_root();

  return MY_ASSERT_RESULT();
}
