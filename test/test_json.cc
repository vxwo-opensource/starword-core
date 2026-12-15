#include <string>

#include "../src/star_json.h"
#include "my_assert.h"

const std::u16string word_phone(u"phone");

void setupNormalEngine(StarJson& engine) {
  StarJsonAddWord(&engine, (skchar_t*)word_phone.data(), word_phone.size());
  StarJsonFinishAdd(&engine);
}

std::u16string escapeJsonText(const std::u16string& text) {
  std::u16string result;
  for (size_t i = 0; i < text.size(); i++) {
    if (text[i] == u'\\' || text[i] == u'"') {
      result += u'\\';
    }
    result += text[i];
  }
  return result;
}

std::u16string quoteJsonText(const std::u16string& text) {
  return u"\"" + escapeJsonText(text) + u"\"";
}

void test_process_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\":\"12345678\"}");
  std::u16string target(u"{\"phone\":\"12****78\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_false20() {
  StarJsonOptions options{false, {2, 0}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\":\"12345678\"}");
  std::u16string target(u"{\"phone\":\"12******\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_false02() {
  StarJsonOptions options{false, {0, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\":\"12345678\"}");
  std::u16string target(u"{\"phone\":\"******78\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_true11() {
  StarJsonOptions options{true, {1, 1}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"PhoNE\":\"12345678\"}");
  std::u16string target(u"{\"PhoNE\":\"1******8\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_true00() {
  StarJsonOptions options{true, {0, 0}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"PhoNE\":\"12345678\"}");
  std::u16string target(u"{\"PhoNE\":\"********\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_true21() {
  StarJsonOptions options{true, {2, 1}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"PhoNE\":\"12345678\"}");
  std::u16string target(u"{\"PhoNE\":\"12*****8\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());

  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_ignore_nokey_true00() {
  StarJsonOptions options{true, {0, 0}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"mobile\":\"12345678\"}");
  std::u16string target(u"{\"mobile\":\"12345678\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_ignore_number_true00() {
  StarJsonOptions options{true, {0, 0}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\":-123457.E23");
  std::u16string target(u"{\"phone\":-123457.E23");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_empty_false22() {
  StarJsonOptions options{true, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\":\"\"}");
  std::u16string target(u"{\"phone\":\"\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_array_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\":[\"12345678\",12345678,\"12345678\"]}");
  std::u16string target(u"{\"phone\":[\"12****78\",12345678,\"12****78\"]}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_array_object_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\":[{\"phone\":\"12345678\"}]}");
  std::u16string target(u"{\"phone\":[{\"phone\":\"12****78\"}]}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_ignore_empty_word_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  std::u16string word(u"");
  StarMethod method{2, 2};
  StarJsonAddWord(&engine, (skchar_t*)word.data(), word.size());
  StarJsonAddWordWithMethod(&engine, (skchar_t*)word.data(), word.size(),
                            &method);
  StarJsonFinishAdd(&engine);
  MY_ASSERT_ON(StarJsonIsEmpty(&engine));

  std::u16string source(u"{\"\":\"12345678\"}");
  std::u16string target(u"{\"\":\"12345678\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_level_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\":{\"phone\":\"12345678\"}}");
  std::u16string target(u"{\"phone\":{\"phone\":\"12****78\"}}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_multiple_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source1(u"{\"phone\":\"12345678\",\"phone\":\"12345678\"}");
  std::u16string target1(u"{\"phone\":\"12****78\",\"phone\":\"12****78\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source1.data(), source1.size());
  MY_ASSERT_ON(source1.compare(target1) == 0);

  std::u16string source2(u"{\"phone\":null,\"phone\":\"12345678\"}");
  std::u16string target2(u"{\"phone\":null,\"phone\":\"12****78\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source2.data(), source2.size());
  MY_ASSERT_ON(source2.compare(target2) == 0);

  std::u16string source3(u"{\"phone\",\"phone\":\"12345678\"}");
  std::u16string target3(u"{\"phone\",\"phone\":\"12****78\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source3.data(), source3.size());
  MY_ASSERT_ON(source3.compare(target3) == 0);

  std::u16string source4(u"{\"phone\":\"phone\",\"phone\":\"12345678\"}");
  std::u16string target4(u"{\"phone\":\"ph*ne\",\"phone\":\"12****78\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source4.data(), source4.size());
  MY_ASSERT_ON(source4.compare(target4) == 0);

  std::u16string source5(u"{\"phone\":,\"phone\":\"12345678\"}");
  std::u16string target5(u"{\"phone\":,\"phone\":\"12****78\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source5.data(), source5.size());
  MY_ASSERT_ON(source5.compare(target5) == 0);
  StarJsonDestroy(&engine);
}

void test_process_inline_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\": {\\\"phone\\\": \\\"12345678\\\"}}");
  std::u16string target(u"{\"phone\": {\\\"phone\\\": \\\"12****78\\\"}}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_escape_double_quote_first_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\":\"\\\"12345678\"}");
  std::u16string target(u"{\"phone\":\"\\\"******78\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_escape_double_quote_middle_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\":\"12345\\\"678\"}");
  std::u16string target(u"{\"phone\":\"12******78\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_escape_double_quote_end_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\":\"12345678\\\"\"}");
  std::u16string target(u"{\"phone\":\"12******\\\"\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_escape_back_slash_on_end_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\":\"12345678\\\\\"}");
  std::u16string target(u"{\"phone\":\"12******\\\\\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_escape_back_slash_only_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\":\"\\\\\\\\\\\\\"}");
  std::u16string target(u"{\"phone\":\"\\\\**\\\\\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source.data(), source.size());
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_escape_inline_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source1(u"{\"phone\": \"{\\\"phone\\\":\\\"12345678\\\"}\"}");
  std::u16string target1(u"{\"phone\": \"{\\********************\"}\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source1.data(), source1.size());
  MY_ASSERT_ON(source1.compare(target1) == 0);

  std::u16string source2(u"{\"mobile\": \"{\\\"phone\\\":\\\"12345678\\\"}\"}");
  std::u16string target2(u"{\"mobile\": \"{\\\"phone\\\":\\\"12****78\\\"}\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source2.data(), source2.size());
  MY_ASSERT_ON(source2.compare(target2) == 0);
  StarJsonDestroy(&engine);
}

void test_process_false22_and_email21() {
  std::u16string word_email1(u"email");
  std::u16string word_email2(u"userEmail");

  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  StarMethod email_method{2, 1, u'@'};
  StarJsonAddWordWithMethod(&engine, (skchar_t*)word_email1.data(),
                            word_email1.size(), &email_method);
  StarJsonAddWordWithMethod(&engine, (skchar_t*)word_email2.data(),
                            word_email2.size(), &email_method);
  setupNormalEngine(engine);

  std::u16string source1(u"{\"phone\":\"12345678\"}");
  std::u16string target1(u"{\"phone\":\"12****78\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source1.data(), source1.size());
  MY_ASSERT_ON(source1.compare(target1) == 0);

  std::u16string source2(u"{\"email\":\"12345678@example.com\"}");
  std::u16string target2(u"{\"email\":\"12*****8@example.com\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source2.data(), source2.size());
  MY_ASSERT_ON(source2.compare(target2) == 0);

  std::u16string source3(u"{\"userEmail\":\"@example.com\"}");
  std::u16string target3(u"{\"userEmail\":\"@example.com\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source3.data(), source3.size());
  MY_ASSERT_ON(source3.compare(target3) == 0);

  std::u16string source4(u"{\"userEmail\":\"12345678\"}");
  std::u16string target4(u"{\"userEmail\":\"12*****8\"}");
  StarJsonProcessBuffer(&engine, (skchar_t*)source4.data(), source4.size());
  MY_ASSERT_ON(source4.compare(target4) == 0);
  StarJsonDestroy(&engine);
}

void test_empty_engine() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  StarJsonFinishAdd(&engine);
  MY_ASSERT_ON(StarJsonIsEmpty(&engine));

  std::u16string source(u"{\"phone\":\"12345678\"}");
  MY_ASSERT_ON(!StarJsonProcessBuffer(&engine, (skchar_t*)source.data(),
                                      source.size()));
  MY_ASSERT_ON(source.compare(u"{\"phone\":\"12345678\"}") == 0);
  StarJsonDestroy(&engine);
}

void test_process_no_key_returns_false() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"mobile\":\"12345678\"}");
  MY_ASSERT_ON(!StarJsonProcessBuffer(&engine, (skchar_t*)source.data(),
                                      source.size()));
  MY_ASSERT_ON(source.compare(u"{\"mobile\":\"12345678\"}") == 0);
  StarJsonDestroy(&engine);
}

void test_process_spaces_around_colon_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\" : \"12345678\"}");
  std::u16string target(u"{\"phone\" : \"12****78\"}");
  MY_ASSERT_ON(StarJsonProcessBuffer(&engine, (skchar_t*)source.data(),
                                     source.size()));
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_ignore_json_whitespace_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source1(u"{\"phone\"\t: \"12345678\"}");
  MY_ASSERT_ON(!StarJsonProcessBuffer(&engine, (skchar_t*)source1.data(),
                                      source1.size()));
  MY_ASSERT_ON(source1.compare(u"{\"phone\"\t: \"12345678\"}") == 0);

  std::u16string source2(u"{\"phone\":\n\"12345678\"}");
  MY_ASSERT_ON(!StarJsonProcessBuffer(&engine, (skchar_t*)source2.data(),
                                      source2.size()));
  MY_ASSERT_ON(source2.compare(u"{\"phone\":\n\"12345678\"}") == 0);
  StarJsonDestroy(&engine);
}

void test_process_array_after_container_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\":[{\"a\":\"1\"},\"12345678\"]}");
  MY_ASSERT_ON(!StarJsonProcessBuffer(&engine, (skchar_t*)source.data(),
                                      source.size()));
  MY_ASSERT_ON(
      source.compare(u"{\"phone\":[{\"a\":\"1\"},\"12345678\"]}") == 0);
  StarJsonDestroy(&engine);
}

void test_process_array_mixed_container_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(
      u"{\"phone\":[\"12345678\",{\"phone\":\"12345678\"}]}");
  std::u16string target(
      u"{\"phone\":[\"12****78\",{\"phone\":\"12****78\"}]}");
  MY_ASSERT_ON(StarJsonProcessBuffer(&engine, (skchar_t*)source.data(),
                                     source.size()));
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_empty_containers_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source1(u"{\"phone\":{}}");
  MY_ASSERT_ON(!StarJsonProcessBuffer(&engine, (skchar_t*)source1.data(),
                                      source1.size()));
  MY_ASSERT_ON(source1.compare(u"{\"phone\":{}}") == 0);

  std::u16string source2(u"{\"phone\":[]}");
  MY_ASSERT_ON(!StarJsonProcessBuffer(&engine, (skchar_t*)source2.data(),
                                      source2.size()));
  MY_ASSERT_ON(source2.compare(u"{\"phone\":[]}") == 0);

  std::u16string source3(u"{\"phone\":[null,true,false,123,-1.5e+10]}");
  MY_ASSERT_ON(!StarJsonProcessBuffer(&engine, (skchar_t*)source3.data(),
                                      source3.size()));
  MY_ASSERT_ON(
      source3.compare(u"{\"phone\":[null,true,false,123,-1.5e+10]}") == 0);
  StarJsonDestroy(&engine);
}

void test_process_short_value_borders() {
  StarJsonOptions options{false, {1, 1}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source1(u"{\"phone\":\"\"}");
  MY_ASSERT_ON(!StarJsonProcessBuffer(&engine, (skchar_t*)source1.data(),
                                      source1.size()));
  MY_ASSERT_ON(source1.compare(u"{\"phone\":\"\"}") == 0);

  std::u16string source2(u"{\"phone\":\"a\"}");
  MY_ASSERT_ON(StarJsonProcessBuffer(&engine, (skchar_t*)source2.data(),
                                     source2.size()));
  MY_ASSERT_ON(source2.compare(u"{\"phone\":\"*\"}") == 0);

  std::u16string source3(u"{\"phone\":\"ab\"}");
  MY_ASSERT_ON(StarJsonProcessBuffer(&engine, (skchar_t*)source3.data(),
                                     source3.size()));
  MY_ASSERT_ON(source3.compare(u"{\"phone\":\"a*\"}") == 0);

  std::u16string source4(u"{\"phone\":\"abc\"}");
  MY_ASSERT_ON(StarJsonProcessBuffer(&engine, (skchar_t*)source4.data(),
                                     source4.size()));
  MY_ASSERT_ON(source4.compare(u"{\"phone\":\"a*c\"}") == 0);
  StarJsonDestroy(&engine);
}

void test_process_valid_escapes_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\":\"a\\nb\\tc\\\\d\\\"e\\/f\\u0041\"}");
  std::u16string target(u"{\"phone\":\"a\\");
  target += std::u16string(18, u'*');
  target += u"41\"}";
  MY_ASSERT_ON(StarJsonProcessBuffer(&engine, (skchar_t*)source.data(),
                                     source.size()));
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_escape_unicode_surrogate_false22() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string source(u"{\"phone\":\"\\uD834\\uDD1E\"}");
  std::u16string target(u"{\"phone\":\"\\u********1E\"}");
  MY_ASSERT_ON(StarJsonProcessBuffer(&engine, (skchar_t*)source.data(),
                                     source.size()));
  MY_ASSERT_ON(source.compare(target) == 0);
  StarJsonDestroy(&engine);
}

void test_process_nested_quoted_json_escape() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  setupNormalEngine(engine);

  std::u16string base(u"{\"phone\":\"12345678\"}");
  std::u16string target_base(u"{\"phone\":\"12****78\"}");
  for (int level = 1; level <= 3; level++) {
    base = quoteJsonText(base);
    target_base = quoteJsonText(target_base);
    std::u16string source = u"{\"data\":" + base + u"}";
    std::u16string target = u"{\"data\":" + target_base + u"}";
    MY_ASSERT_ON(StarJsonProcessBuffer(&engine, (skchar_t*)source.data(),
                                       source.size()));
    MY_ASSERT_ON(source.compare(target) == 0);
  }
  StarJsonDestroy(&engine);
}

void test_process_utf16_surrogate_borders() {
  struct Utf16Case {
    StarJsonOptions options;
    const char16_t* target;
  };
  const Utf16Case cases[] = {
      {{false, {0, 0}}, u"{\"phone\":\"**********\"}"},
      {{false, {1, 0}}, u"{\"phone\":\"𝄞********\"}"},
      {{false, {0, 1}}, u"{\"phone\":\"********𝄞\"}"},
      {{false, {2, 0}}, u"{\"phone\":\"𝄞********\"}"},
      {{false, {0, 2}}, u"{\"phone\":\"********𝄞\"}"},
  };
  for (int i = 0; i < 5; i++) {
    StarJson engine;
    StarJsonInit(&engine, &cases[i].options);
    setupNormalEngine(engine);

    std::u16string source(u"{\"phone\":\"𝄞𝄞𝄞𝄞𝄞\"}");
    std::u16string target(cases[i].target);
    MY_ASSERT_ON(StarJsonProcessBuffer(&engine, (skchar_t*)source.data(),
                                       source.size()));
    MY_ASSERT_ON(source.compare(target) == 0);
    StarJsonDestroy(&engine);
  }
}

void test_add_duplicate_word_with_method() {
  std::u16string word_email(u"email");
  StarMethod email_method{2, 1, u'@'};

  StarJsonOptions options1{false, {0, 0}};
  StarJson engine1;
  StarJsonInit(&engine1, &options1);
  StarJsonAddWordWithMethod(&engine1, (skchar_t*)word_email.data(),
                            word_email.size(), &email_method);
  StarJsonAddWord(&engine1, (skchar_t*)word_email.data(), word_email.size());
  StarJsonFinishAdd(&engine1);

  std::u16string source1(u"{\"email\":\"12345678@example.com\"}");
  std::u16string target1(u"{\"email\":\"12*****8@example.com\"}");
  MY_ASSERT_ON(StarJsonProcessBuffer(&engine1, (skchar_t*)source1.data(),
                                     source1.size()));
  MY_ASSERT_ON(source1.compare(target1) == 0);
  StarJsonDestroy(&engine1);

  StarJsonOptions options2{false, {0, 0}};
  StarJson engine2;
  StarJsonInit(&engine2, &options2);
  StarJsonAddWord(&engine2, (skchar_t*)word_email.data(), word_email.size());
  StarJsonAddWordWithMethod(&engine2, (skchar_t*)word_email.data(),
                            word_email.size(), &email_method);
  StarJsonFinishAdd(&engine2);

  std::u16string source2(u"{\"email\":\"12345678@example.com\"}");
  std::u16string target2(u"{\"email\":\"");
  target2 += std::u16string(20, u'*');
  target2 += u"\"}";
  MY_ASSERT_ON(StarJsonProcessBuffer(&engine2, (skchar_t*)source2.data(),
                                     source2.size()));
  MY_ASSERT_ON(source2.compare(target2) == 0);
  StarJsonDestroy(&engine2);
}

int main(int argc, char* argv[]) {
  test_process_false22();
  test_process_false20();
  test_process_false02();
  test_process_true11();
  test_process_true00();
  test_process_true21();
  test_ignore_nokey_true00();
  test_ignore_number_true00();
  test_process_empty_false22();
  test_process_array_false22();
  test_process_array_object_false22();
  test_ignore_empty_word_false22();
  test_process_level_false22();
  test_process_multiple_false22();
  test_process_inline_false22();
  test_process_escape_double_quote_first_false22();
  test_process_escape_double_quote_middle_false22();
  test_process_escape_double_quote_end_false22();
  test_process_escape_back_slash_on_end_false22();
  test_process_escape_back_slash_only_false22();
  test_process_escape_inline_false22();

  test_process_false22_and_email21();

  test_empty_engine();
  test_process_no_key_returns_false();
  test_process_spaces_around_colon_false22();
  test_ignore_json_whitespace_false22();
  test_process_array_after_container_false22();
  test_process_array_mixed_container_false22();
  test_process_empty_containers_false22();
  test_process_short_value_borders();
  test_process_valid_escapes_false22();
  test_process_escape_unicode_surrogate_false22();
  test_process_nested_quoted_json_escape();
  test_process_utf16_surrogate_borders();
  test_add_duplicate_word_with_method();

  return MY_ASSERT_RESULT();
}
