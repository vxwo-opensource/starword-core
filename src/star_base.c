#include "star_base.h"

static bool IsUtf16LowSurrogate(skchar_t value) {
  return value >= 0xDC00 && value <= 0xDFFF;
}

void StarBaseInit(StarBase *base, bool ignore_case) {
  TrieTreeInit(&base->tree_, ignore_case);
}

void StarBaseDestroy(StarBase *base) {
  TrieTreeDestroy(&base->tree_);
}

bool StarBaseIsEmpty(const StarBase *base) {
  return TrieTreeIsEmpty(&base->tree_);
}

void StarBaseFinishAdd(StarBase *base) {
  TrieTreeFinishAdd(&base->tree_);
}

void StarBaseAddWord(StarBase *base, const skchar_t *buffer, size_t length) {
  TrieTreeAddWord(&base->tree_, buffer, length, NULL);
}

bool StarBaseIsMethodEqual(const StarMethod *a, const StarMethod *b) {
  return a->left_border == b->left_border &&
         a->right_border == b->right_border &&
         a->right_border_char == b->right_border_char;
}

bool StarBaseProcessBuffer(skchar_t *buffer, size_t length,
                           const StarMethod *method) {
  StarStatistics statistics = {0};

  StarBaseStarPartialBuffer(&statistics, buffer, 0, length, method);

  return statistics.process_count > 0;
}

void StarBaseStarPartialBuffer(StarStatistics *statistics, skchar_t *buffer,
                               size_t start_index, size_t stop_index,
                               const StarMethod *method) {
  if (method->right_border_char != kNULL) {
    bool found = false;
    size_t op = stop_index;
    while (op > start_index) {
      op -= 1;
      if (buffer[op] == method->right_border_char) {
        found = true;
        break;
      }
    }
    if (found) {
      stop_index = op;
    }
  }

  size_t effective = stop_index - start_index;
  if (effective < 1) {
    return;
  }

  size_t left_border = method->left_border;
  if (left_border >= effective) {
    left_border = effective - 1;
  }

#ifdef SKC_USE_UTF16
  if (left_border > 0 &&
      IsUtf16LowSurrogate(buffer[start_index + left_border])) {
    left_border += 1;
  }
#endif

  size_t right_border = method->right_border;
  if (right_border >= effective - left_border) {
    right_border = 0;
  }

#ifdef SKC_USE_UTF16
  if (right_border > 0 &&
      IsUtf16LowSurrogate(buffer[stop_index - right_border])) {
    right_border += 1;
  }
#endif

  if (left_border > 0) {
    start_index += left_border;
  }
  if (right_border > 0) {
    stop_index -= right_border;
  }

  effective = stop_index - start_index;
  if (effective < 1) {
    return;
  }

  statistics->process_count += 1;
  statistics->character_total += effective;

  size_t pos = start_index;
  while (pos + 4 < stop_index) {
    buffer[pos] = kSTAR;
    buffer[pos + 1] = kSTAR;
    buffer[pos + 2] = kSTAR;
    buffer[pos + 3] = kSTAR;
    pos += 4;
  }
  while (pos < stop_index) {
    buffer[pos++] = kSTAR;
  }
}
