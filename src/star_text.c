#include "star_text.h"

void StarTextInit(StarText *engine, const StarTextOptions *options) {
  StarBaseInit(&engine->base_, options->ignore_case);
  engine->method_.left_border = options->left_border;
  engine->method_.right_border = options->right_border;
  engine->method_.right_border_char = kNULL;
}

void StarTextDestroy(StarText *engine) {
  StarBaseDestroy(&engine->base_);
}

void StarTextAddWord(StarText *engine, const skchar_t *buffer, size_t length) {
  StarBaseAddWord(&engine->base_, buffer, length);
}

void StarTextFinishAdd(StarText *engine) {
  StarBaseFinishAdd(&engine->base_);
}

bool StarTextIsEmpty(const StarText *engine) {
  return StarBaseIsEmpty(&engine->base_);
}

bool StarTextProcessBuffer(StarText *engine, skchar_t *buffer, size_t length) {
  TrieFound found = {0};
  StarStatistics statistics = {0};

  size_t pos = 0;
  while (pos < length) {
    if (!TrieTreeSearchWord(&engine->base_.tree_, &found, buffer, pos,
                            length)) {
      break;
    }

    pos = found.stop_index;
    StarBaseStarPartialBuffer(&statistics, buffer, found.start_index,
                              found.stop_index, &engine->method_);
  }

  return statistics.process_count > 0;
}
