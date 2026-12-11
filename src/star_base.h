#ifndef SKC_STAR_BASE_H_
#define SKC_STAR_BASE_H_

#include "trie_tree.h"

#define kNULL ((skchar_t)0x0)
#define kSTAR ((skchar_t)'*')

typedef struct StarMethod {
  size_t left_border;
  size_t right_border;
  skchar_t right_border_char;
} StarMethod;

typedef struct StarStatistics {
  size_t process_count;
  size_t character_total;
} StarStatistics;

typedef struct StarBase {
  TrieTree tree_;
} StarBase;

#ifdef __cplusplus
extern "C" {
#endif

void StarBaseInit(StarBase *base, bool ignore_case);
void StarBaseDestroy(StarBase *base);
bool StarBaseIsEmpty(const StarBase *base);
void StarBaseFinishAdd(StarBase *base);
void StarBaseAddWord(StarBase *base, const skchar_t *buffer, size_t length);
bool StarBaseProcessBuffer(skchar_t *buffer, size_t length,
                           const StarMethod *method);
bool StarBaseIsMethodEqual(const StarMethod *a, const StarMethod *b);
void StarBaseStarPartialBuffer(StarStatistics *statistics, skchar_t *buffer,
                               size_t start_index, size_t stop_index,
                               const StarMethod *method);

#ifdef __cplusplus
}
#endif

#endif
