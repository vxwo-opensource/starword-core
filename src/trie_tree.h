#ifndef SKC_TRIE_TREE_H_
#define SKC_TRIE_TREE_H_

#include "skc_base.h"

typedef struct TrieFound {
  size_t start_index;
  size_t stop_index;
  const void *payload;
} TrieFound;

struct TrieNode;
struct TrieStage;

typedef struct TrieTree {
  struct TrieNode *nodes_;
  skchar_t *edge_keys_;
  uint32_t *edge_children_;
  uint32_t *root_table_;
  struct TrieStage *stage_;
  bool ignore_case_;
  bool finished_;
} TrieTree;

#ifdef __cplusplus
extern "C" {
#endif

void TrieTreeInit(TrieTree *tree, bool ignore_case);
void TrieTreeDestroy(TrieTree *tree);
bool TrieTreeIsEmpty(const TrieTree *tree);
void TrieTreeAddWord(TrieTree *tree, const skchar_t *buffer, size_t length,
                     const void *payload);
void TrieTreeAddWordWithPrefix(TrieTree *tree, skchar_t prefix,
                               const skchar_t *buffer, size_t length,
                               const void *payload);
void TrieTreeFinishAdd(TrieTree *tree);
bool TrieTreeSearchWord(const TrieTree *tree, TrieFound *found,
                        const skchar_t *buffer, size_t start_index,
                        size_t stop_index);

#ifdef __cplusplus
}
#endif

#endif
