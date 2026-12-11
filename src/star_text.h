#ifndef SKC_STAR_TEXT_H_
#define SKC_STAR_TEXT_H_

#include "star_base.h"

typedef struct StarTextOptions {
  bool ignore_case;
  size_t left_border;
  size_t right_border;
} StarTextOptions;

typedef struct StarText {
  StarBase base_;
  StarMethod method_;
} StarText;

#ifdef __cplusplus
extern "C" {
#endif

void StarTextInit(StarText *engine, const StarTextOptions *options);
void StarTextDestroy(StarText *engine);
void StarTextAddWord(StarText *engine, const skchar_t *buffer, size_t length);
void StarTextFinishAdd(StarText *engine);
bool StarTextIsEmpty(const StarText *engine);
bool StarTextProcessBuffer(StarText *engine, skchar_t *buffer, size_t length);

#ifdef __cplusplus
}
#endif

#endif
