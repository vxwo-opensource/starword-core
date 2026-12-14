#include "star_json.h"

#include <stdlib.h>

static const skchar_t kBLANK = ' ';
static const skchar_t kCOLON = ':';
static const skchar_t kCOMMA = ',';
static const skchar_t kBACKSLASH = '\\';
static const skchar_t kDOUBLE_QUOTE = '\"';
static const skchar_t kLEFT_BRACE = '{';
static const skchar_t kLEFT_BRACKET = '[';

struct StarJsonLocal {
  StarMethod **methods;
  size_t method_count;
  size_t method_capacity;
};

static void *AllocOrAbort(size_t size) {
  void *memory = malloc(size);
  if (memory == NULL) {
    abort();
  }
  return memory;
}

static void *ReallocOrAbort(void *memory, size_t size) {
  void *result = realloc(memory, size);
  if (result == NULL) {
    abort();
  }
  return result;
}

static size_t BufferSkipChar(const skchar_t *buffer, skchar_t ch,
                             size_t start_index, size_t stop_index) {
  size_t pos = start_index;
  while (pos < stop_index && buffer[pos] == ch) {
    ++pos;
  }
  return pos - start_index;
}

static size_t BufferForwardSkipChar(const skchar_t *buffer, skchar_t ch,
                                    size_t first_index, size_t last_index) {
  size_t pos = last_index;
  size_t min_index = first_index == 0 ? 1 : first_index;
  while (pos >= min_index && buffer[pos] == ch) {
    --pos;
  }
  return last_index - pos;
}

static bool BufferIndexOfStr(size_t *out_index, const skchar_t *buffer,
                             size_t start_index, size_t stop_index,
                             const skchar_t *str, size_t str_start_index,
                             size_t str_stop_index) {
  const size_t str_count = str_stop_index - str_start_index;

  const skchar_t first_char = str[str_start_index];
  const size_t last_index = stop_index - str_count;
  for (size_t i = start_index; i <= last_index; i++) {
    if (buffer[i] != first_char) {
      while (++i <= last_index && buffer[i] != first_char) {
      }
    }

    if (i <= last_index) {
      size_t j = i + 1;
      size_t end = j + str_count - 1;
      for (size_t k = str_start_index + 1; j < end && buffer[j] == str[k];
           j++, k++) {
      }
      if (j == end) {
        *out_index = i;
        return true;
      }
    }
  }

  return false;
}

static bool SmartSearchTargetChar(size_t *out_index, const skchar_t *buffer,
                                  skchar_t skip, skchar_t target,
                                  size_t start_index, size_t stop_index) {
  if (start_index >= stop_index) {
    return false;
  }

  size_t pos = start_index;
  if (buffer[pos] == skip) {
    pos += BufferSkipChar(buffer, skip, pos, stop_index);
    if (pos >= stop_index) {
      return false;
    }
  }

  if (buffer[pos] != target) {
    return false;
  }

  *out_index = pos + 1;
  return true;
}

static void StarJsonPartialBuffer(StarStatistics *statistics,
                                  skchar_t *buffer, size_t start_index,
                                  size_t stop_index,
                                  const StarMethod *method) {
  if (start_index > 0 && buffer[start_index - 1] == kBACKSLASH &&
      BufferForwardSkipChar(buffer, kBACKSLASH, 0, start_index - 1) % 2 != 0) {
    start_index += 1;
  }

  if (stop_index > 0 && buffer[stop_index - 1] == kBACKSLASH &&
      BufferForwardSkipChar(buffer, kBACKSLASH, start_index,
                            stop_index - 1) % 2 != 0) {
    stop_index -= 1;
  }

  StarBaseStarPartialBuffer(statistics, buffer, start_index, stop_index,
                            method);
}

static size_t ProcessSimpleValue(StarStatistics *statistics,
                                 skchar_t *buffer, size_t start_index,
                                 size_t stop_index,
                                 const StarMethod *method) {
  size_t pos = start_index;
  while (pos < stop_index) {
    const skchar_t ch = buffer[pos];
    if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
          (ch >= '0' && ch <= '9') || ch == '.' || ch == '-' || ch == '+')) {
      break;
    }

    ++pos;
  }
  if (pos > start_index) {
    return pos;
  }

  size_t value_begin_index = 0;
  if (!SmartSearchTargetChar(&value_begin_index, buffer, kBACKSLASH,
                             kDOUBLE_QUOTE, start_index, stop_index)) {
    return start_index;
  }

  size_t value_end_index = 0;
  const size_t wrapper_length = value_begin_index - start_index;

  pos = value_begin_index;
  while (pos < stop_index) {
    if (!BufferIndexOfStr(&value_end_index, buffer, pos, stop_index, buffer,
                          start_index, value_begin_index)) {
      break;
    }

    const size_t backslash_count = BufferForwardSkipChar(
        buffer, kBACKSLASH, value_begin_index, value_end_index - 1);
    if (backslash_count % 2 == 0) {
      break;
    }

    pos = value_end_index + wrapper_length;
  }

  if (value_end_index == 0) {
    return start_index;
  }

  if (value_end_index > value_begin_index) {
    StarJsonPartialBuffer(statistics, buffer, value_begin_index,
                          value_end_index, method);
  }

  return value_end_index + wrapper_length;
}

static size_t ProcessComplexValue(StarStatistics *statistics,
                                  skchar_t *buffer, size_t start_index,
                                  size_t stop_index, bool enter_array,
                                  const StarMethod *method) {
  const size_t begin_index =
      start_index + BufferSkipChar(buffer, kBLANK, start_index, stop_index);
  if (begin_index >= stop_index) {
    return begin_index;
  }

  const skchar_t first_char = buffer[begin_index];

  if (first_char == kLEFT_BRACE) {
    return begin_index + 1;
  }

  if (first_char != kLEFT_BRACKET) {
    return ProcessSimpleValue(statistics, buffer, begin_index, stop_index,
                              method);
  }

  if (!enter_array) {
    return begin_index + 1;
  }

  size_t pos = begin_index + 1;
  while (pos < stop_index) {
    size_t next_index = ProcessComplexValue(statistics, buffer, pos, stop_index,
                                            false, method);

    next_index += BufferSkipChar(buffer, kBLANK, next_index, stop_index);
    if (next_index >= stop_index) {
      pos = next_index;
      break;
    }

    if (buffer[next_index] != kCOMMA) {
      // Container elements resume inside the container for outer key matching;
      // scalar elements following a container are intentionally unsupported.
      pos = next_index;
      break;
    }

    pos = next_index + 1;
  }
  return pos;
}

void StarJsonInit(StarJson *engine, const StarJsonOptions *options) {
  StarBaseInit(&engine->base_, options->ignore_case);
  engine->method_ = options->method;
  engine->local_ =
      (struct StarJsonLocal *)AllocOrAbort(sizeof(struct StarJsonLocal));
  engine->local_->methods = NULL;
  engine->local_->method_count = 0;
  engine->local_->method_capacity = 0;
}

void StarJsonDestroy(StarJson *engine) {
  if (engine->local_ != NULL) {
    for (size_t i = 0; i < engine->local_->method_count; ++i) {
      free(engine->local_->methods[i]);
    }
    free(engine->local_->methods);
    free(engine->local_);
    engine->local_ = NULL;
  }
  StarBaseDestroy(&engine->base_);
}

void StarJsonAddWord(StarJson *engine, const skchar_t *buffer, size_t length) {
  TrieTreeAddWordWithPrefix(&engine->base_.tree_, kDOUBLE_QUOTE, buffer,
                            length, NULL);
}

void StarJsonAddWordWithMethod(StarJson *engine, const skchar_t *buffer,
                               size_t length, const StarMethod *method) {
  if (length == 0) {
    return;
  }
  StarMethod *target = NULL;
  for (size_t i = 0; i < engine->local_->method_count; ++i) {
    if (StarBaseIsMethodEqual(engine->local_->methods[i], method)) {
      target = engine->local_->methods[i];
      break;
    }
  }

  if (target == NULL) {
    target = (StarMethod *)AllocOrAbort(sizeof(StarMethod));
    *target = *method;
    if (engine->local_->method_count == engine->local_->method_capacity) {
      size_t capacity = engine->local_->method_capacity == 0
                            ? 4
                            : engine->local_->method_capacity * 2;
      engine->local_->methods = (StarMethod **)ReallocOrAbort(
          engine->local_->methods, capacity * sizeof(StarMethod *));
      engine->local_->method_capacity = capacity;
    }
    engine->local_->methods[engine->local_->method_count] = target;
    engine->local_->method_count += 1;
  }

  TrieTreeAddWordWithPrefix(&engine->base_.tree_, kDOUBLE_QUOTE, buffer,
                            length, target);
}

void StarJsonFinishAdd(StarJson *engine) {
  StarBaseFinishAdd(&engine->base_);
}

bool StarJsonIsEmpty(const StarJson *engine) {
  return StarBaseIsEmpty(&engine->base_);
}

bool StarJsonProcessBuffer(StarJson *engine, skchar_t *buffer, size_t length) {
  TrieFound found = {0};
  StarStatistics statistics = {0};

  size_t pos = 0;
  while (pos < length) {
    // Find the KEY prefix
    if (!TrieTreeSearchWord(&engine->base_.tree_, &found, buffer, pos, length) ||
        found.stop_index >= length) {
      break;
    }

    // Find the KEY suffix
    size_t key_next_index = 0;
    if (!SmartSearchTargetChar(&key_next_index, buffer, kBACKSLASH,
                               kDOUBLE_QUOTE, found.stop_index, length)) {
      pos = found.stop_index;
      continue;
    }

    // Find the KEY/VALUE separator
    size_t colon_next_index = 0;
    if (!SmartSearchTargetChar(&colon_next_index, buffer, kBLANK, kCOLON,
                               key_next_index, length)) {
      pos = key_next_index;
      continue;
    }

    const StarMethod *method =
        found.payload == NULL ? &engine->method_
                              : (const StarMethod *)found.payload;
    pos = ProcessComplexValue(&statistics, buffer, colon_next_index, length,
                              true, method);
  }

  return statistics.process_count > 0;
}
