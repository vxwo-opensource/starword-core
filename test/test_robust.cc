#include <random>
#include <string>
#include <vector>

#include "../src/star_json.h"
#include "../src/star_text.h"
#include "my_assert.h"

struct ProcessResult {
  std::u16string output;
  bool processed;
  bool guard_ok;
};

size_t RandRange(std::mt19937& rng, size_t low, size_t high) {
  return low + static_cast<size_t>(rng() % (high - low + 1));
}

ProcessResult RunText(StarText* engine, const std::u16string& input) {
  const skchar_t guard = 0x7F;
  std::vector<skchar_t> buffer(input.size() + 2, guard);
  for (size_t i = 0; i < input.size(); i++) {
    buffer[i + 1] = static_cast<skchar_t>(input[i]);
  }
  ProcessResult result;
  result.processed =
      StarTextProcessBuffer(engine, buffer.data() + 1, input.size());
  result.guard_ok = buffer.front() == guard && buffer.back() == guard;
  result.output.resize(input.size());
  for (size_t i = 0; i < input.size(); i++) {
    result.output[i] = static_cast<char16_t>(buffer[i + 1]);
  }
  return result;
}

ProcessResult RunJson(StarJson* engine, const std::u16string& input) {
  const skchar_t guard = 0x7F;
  std::vector<skchar_t> buffer(input.size() + 2, guard);
  for (size_t i = 0; i < input.size(); i++) {
    buffer[i + 1] = static_cast<skchar_t>(input[i]);
  }
  ProcessResult result;
  result.processed =
      StarJsonProcessBuffer(engine, buffer.data() + 1, input.size());
  result.guard_ok = buffer.front() == guard && buffer.back() == guard;
  result.output.resize(input.size());
  for (size_t i = 0; i < input.size(); i++) {
    result.output[i] = static_cast<char16_t>(buffer[i + 1]);
  }
  return result;
}

bool CheckInvariants(const std::u16string& input,
                     const ProcessResult& result) {
  if (!result.guard_ok || result.output.size() != input.size()) {
    return false;
  }
  bool changed = false;
  for (size_t i = 0; i < input.size(); i++) {
    if (result.output[i] != input[i]) {
      if (result.output[i] != u'*') {
        return false;
      }
      changed = true;
    }
  }
  return result.processed == changed;
}

char16_t FoldChar(char16_t ch, bool ignore_case) {
  if (ignore_case && ch >= u'A' && ch <= u'Z') {
    return static_cast<char16_t>(ch + (u'a' - u'A'));
  }
  return ch;
}

struct TextConfig {
  bool ignore_case;
  size_t left_border;
  size_t right_border;
};

std::u16string RunTextOracle(const std::u16string& input,
                             const std::vector<std::u16string>& words,
                             const TextConfig& config, bool* processed) {
  std::u16string output = input;
  bool any = false;
  size_t pos = 0;
  while (pos < input.size()) {
    size_t best = 0;
    for (size_t w = 0; w < words.size(); w++) {
      const std::u16string& word = words[w];
      if (word.size() <= best || pos + word.size() > input.size()) {
        continue;
      }
      bool match = true;
      for (size_t i = 0; i < word.size(); i++) {
        if (FoldChar(input[pos + i], config.ignore_case) !=
            FoldChar(word[i], config.ignore_case)) {
          match = false;
          break;
        }
      }
      if (match) {
        best = word.size();
      }
    }
    if (best == 0) {
      pos += 1;
      continue;
    }
    size_t start = pos;
    size_t stop = pos + best;
    size_t effective = stop - start;
    size_t left =
        config.left_border >= effective ? effective - 1 : config.left_border;
    size_t right = config.right_border;
    if (right >= effective - left) {
      right = 0;
    }
    start += left;
    stop -= right;
    for (size_t i = start; i < stop; i++) {
      output[i] = u'*';
      any = true;
    }
    pos += best;
  }
  *processed = any;
  return output;
}

void test_text_random_oracle() {
  const TextConfig configs[] = {
      {false, 0, 0},
      {false, 2, 1},
      {true, 1, 1},
      {true, 0, 2},
      {false, 2, 2},
  };
  const std::u16string alphabet(u"abcdeABCDE ");
  std::mt19937 rng(20261215);
  for (int c = 0; c < 5; c++) {
    const TextConfig& config = configs[c];
    StarTextOptions options{config.ignore_case, config.left_border,
                            config.right_border};
    StarText engine;
    StarTextInit(&engine, &options);
    std::vector<std::u16string> words;
    for (int i = 0; i < 40; i++) {
      size_t length = RandRange(rng, 1, 6);
      std::u16string word;
      for (size_t j = 0; j < length; j++) {
        word += alphabet[RandRange(rng, 0, alphabet.size() - 1)];
      }
      words.push_back(word);
      StarTextAddWord(&engine, (skchar_t*)word.data(), word.size());
    }
    StarTextFinishAdd(&engine);
    bool ok = true;
    for (int i = 0; i < 80; i++) {
      size_t length = RandRange(rng, 0, 60);
      std::u16string input;
      for (size_t j = 0; j < length; j++) {
        input += alphabet[RandRange(rng, 0, alphabet.size() - 1)];
      }
      ProcessResult result = RunText(&engine, input);
      bool expected_processed = false;
      std::u16string expected =
          RunTextOracle(input, words, config, &expected_processed);
      if (!CheckInvariants(input, result) || result.output != expected ||
          result.processed != expected_processed) {
        ok = false;
      }
    }
    MY_ASSERT_ON(ok);
    StarTextDestroy(&engine);
  }
}

bool IsMaskedKey(const std::u16string& key) {
  return key == u"phone" || key == u"email" || key == u"name";
}

std::u16string MaskFlatValue(const std::u16string& value, size_t left_border,
                             size_t right_border) {
  if (value.empty()) {
    return value;
  }
  std::u16string output = value;
  size_t effective = value.size();
  size_t left = left_border >= effective ? effective - 1 : left_border;
  size_t right = right_border;
  if (right >= effective - left) {
    right = 0;
  }
  for (size_t i = left; i < value.size() - right; i++) {
    output[i] = u'*';
  }
  return output;
}

void test_json_flat_random_oracle() {
  struct JsonConfig {
    bool ignore_case;
    size_t left;
    size_t right;
  };
  const JsonConfig configs[] = {
      {false, 0, 0}, {false, 2, 2}, {true, 1, 1}, {false, 0, 2}, {false, 2, 0},
  };
  const std::u16string keys[] = {u"phone", u"email", u"name", u"mobile"};
  const std::u16string words[] = {u"phone", u"email", u"name"};
  std::mt19937 rng(1234567);
  for (int c = 0; c < 5; c++) {
    const JsonConfig& config = configs[c];
    StarJsonOptions options{config.ignore_case, {config.left, config.right}};
    StarJson engine;
    StarJsonInit(&engine, &options);
    for (int w = 0; w < 3; w++) {
      StarJsonAddWord(&engine, (skchar_t*)words[w].data(), words[w].size());
    }
    StarJsonFinishAdd(&engine);
    bool ok = true;
    for (int case_index = 0; case_index < 120; case_index++) {
      std::u16string source(u"{");
      std::u16string expected(u"{");
      for (int k = 0; k < 4; k++) {
        if (k > 0) {
          source += u',';
          expected += u',';
        }
        std::u16string key = keys[k];
        if (config.ignore_case && RandRange(rng, 0, 1) == 1) {
          for (size_t j = 0; j < key.size(); j++) {
            key[j] = static_cast<char16_t>(key[j] - u'a' + u'A');
          }
        }
        std::u16string value;
        size_t length = RandRange(rng, 0, 12);
        for (size_t j = 0; j < length; j++) {
          value += static_cast<char16_t>(u'0' + RandRange(rng, 0, 9));
        }
        std::u16string masked =
            IsMaskedKey(keys[k])
                ? MaskFlatValue(value, config.left, config.right)
                : value;
        source += u'"';
        source += key;
        source += u"\":\"";
        source += value;
        source += u'"';
        expected += u'"';
        expected += key;
        expected += u"\":\"";
        expected += masked;
        expected += u'"';
      }
      source += u'}';
      expected += u'}';
      ProcessResult result = RunJson(&engine, source);
      ProcessResult second = RunJson(&engine, result.output);
      if (!CheckInvariants(source, result) || result.output != expected ||
          !second.guard_ok || second.output != result.output) {
        ok = false;
      }
    }
    MY_ASSERT_ON(ok);
    StarJsonDestroy(&engine);
  }
}

std::u16string RandomJsonString(std::mt19937& rng, size_t max_length) {
  const std::u16string alphabet(u"abc012 ,:{}[]\\\"xyz");
  size_t length = RandRange(rng, 0, max_length);
  std::u16string result;
  result += u'"';
  for (size_t i = 0; i < length; i++) {
    char16_t ch = alphabet[RandRange(rng, 0, alphabet.size() - 1)];
    if (ch == u'\\' || ch == u'"') {
      result += u'\\';
    }
    result += ch;
  }
  size_t extra = RandRange(rng, 0, 9);
  if (extra == 0) {
    result += u"\\u0041";
  } else if (extra == 1) {
    result += u"\\uD834\\uDD1E";
  }
  result += u'"';
  return result;
}

std::u16string RandomJsonNumber(std::mt19937& rng) {
  const std::u16string numbers[] = {
      u"0", u"-1", u"123", u"1.5", u"-2.75e+10", u"1e-3", u"0.0",
  };
  return numbers[RandRange(rng, 0, 6)];
}

std::u16string RandomJsonKey(std::mt19937& rng) {
  const std::u16string fixed[] = {
      u"\"phone\"", u"\"email\"", u"\"mobile\"", u"\"data\"",
  };
  if (RandRange(rng, 0, 1) == 0) {
    return fixed[RandRange(rng, 0, 3)];
  }
  return RandomJsonString(rng, 4);
}

std::u16string RandomJsonValue(std::mt19937& rng, int depth) {
  size_t max_kind = depth > 0 ? 7 : 5;
  size_t kind = RandRange(rng, 0, max_kind);
  if (kind == 0) {
    return RandomJsonString(rng, 6);
  }
  if (kind == 1) {
    return RandomJsonNumber(rng);
  }
  if (kind == 2) {
    return u"true";
  }
  if (kind == 3) {
    return u"false";
  }
  if (kind == 4) {
    return u"null";
  }
  if (kind == 5) {
    return u"\"\"";
  }
  if (kind == 6) {
    std::u16string result(u"[");
    size_t count = RandRange(rng, 0, 4);
    for (size_t i = 0; i < count; i++) {
      if (i > 0) {
        result += u',';
      }
      result += RandomJsonValue(rng, depth - 1);
    }
    result += u']';
    return result;
  }
  std::u16string result(u"{");
  size_t count = RandRange(rng, 0, 4);
  for (size_t i = 0; i < count; i++) {
    if (i > 0) {
      result += u',';
    }
    result += RandomJsonKey(rng);
    result += u':';
    result += RandomJsonValue(rng, depth - 1);
  }
  result += u'}';
  return result;
}

std::u16string RandomJsonDocument(std::mt19937& rng) {
  if (RandRange(rng, 0, 3) == 0) {
    std::u16string result(u"[");
    size_t count = RandRange(rng, 0, 3);
    for (size_t i = 0; i < count; i++) {
      if (i > 0) {
        result += u',';
      }
      result += RandomJsonValue(rng, 2);
    }
    result += u']';
    return result;
  }
  std::u16string result(u"{");
  size_t count = RandRange(rng, 1, 5);
  for (size_t i = 0; i < count; i++) {
    if (i > 0) {
      result += u',';
    }
    if (i == 0) {
      result += u"\"phone\"";
    } else {
      result += RandomJsonKey(rng);
    }
    result += u':';
    result += RandomJsonValue(rng, 2);
  }
  result += u'}';
  return result;
}

void test_json_valid_random_invariants() {
  StarJsonOptions options{false, {2, 2}};
  StarJson engine;
  StarJsonInit(&engine, &options);
  std::u16string word_phone(u"phone");
  std::u16string word_email(u"email");
  StarJsonAddWord(&engine, (skchar_t*)word_phone.data(), word_phone.size());
  StarJsonAddWord(&engine, (skchar_t*)word_email.data(), word_email.size());
  StarJsonFinishAdd(&engine);

  std::mt19937 rng(987654321);
  bool ok = true;
  for (int i = 0; i < 300; i++) {
    std::u16string source = RandomJsonDocument(rng);
    ProcessResult result = RunJson(&engine, source);
    if (!CheckInvariants(source, result)) {
      ok = false;
    }
  }
  MY_ASSERT_ON(ok);
  StarJsonDestroy(&engine);
}

int main(int argc, char* argv[]) {
  test_text_random_oracle();
  test_json_flat_random_oracle();
  test_json_valid_random_invariants();

  return MY_ASSERT_RESULT();
}
