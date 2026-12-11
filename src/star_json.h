#ifndef SKC_STAR_JSON_H_
#define SKC_STAR_JSON_H_

#include "star_base.h"

typedef struct StarJsonOptions {
  bool ignore_case;
  StarMethod method;
} StarJsonOptions;

struct StarJsonLocal;

typedef struct StarJson {
  StarBase base_;
  StarMethod method_;
  struct StarJsonLocal *local_;
} StarJson;

#ifdef __cplusplus
extern "C" {
#endif

void StarJsonInit(StarJson *engine, const StarJsonOptions *options);
void StarJsonDestroy(StarJson *engine);
void StarJsonAddWord(StarJson *engine, const skchar_t *buffer, size_t length);
void StarJsonAddWordWithMethod(StarJson *engine, const skchar_t *buffer,
                               size_t length, const StarMethod *method);
void StarJsonFinishAdd(StarJson *engine);
bool StarJsonIsEmpty(const StarJson *engine);
bool StarJsonProcessBuffer(StarJson *engine, skchar_t *buffer, size_t length);

#ifdef __cplusplus
}
#endif

#endif
