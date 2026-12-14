#include "trie_tree.h"

#include <stdlib.h>
#include <string.h>

#define kTrieLinearThreshold 16
#define kTrieRootTableThreshold 32
#define kTrieRootTableSize 65536

struct TrieNode {
  uint32_t edge_begin;
  uint16_t edge_count;
  bool is_word;
  const void *payload;
};

typedef struct StageWord {
  union {
    size_t offset;
    const skchar_t *text;
  } data;
  uint32_t length;
  uint32_t order;
  const void *payload;
} StageWord;

struct TrieStage {
  skchar_t *text;
  size_t text_size;
  size_t text_capacity;
  StageWord *words;
  size_t word_count;
  size_t word_capacity;
};

typedef struct BuildFrame {
  uint32_t node;
  uint32_t lo;
  uint32_t hi;
  size_t depth;
} BuildFrame;

typedef struct BuildStack {
  BuildFrame *frames;
  size_t count;
  size_t capacity;
} BuildStack;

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

static skchar_t FoldChar(skchar_t ch) {
  if (ch >= 'A' && ch <= 'Z') {
    return (skchar_t)(ch + ('a' - 'A'));
  }
  return ch;
}

static struct TrieStage *StageEnsure(TrieTree *tree) {
  if (tree->stage_ == NULL) {
    tree->stage_ = (struct TrieStage *)AllocOrAbort(sizeof(struct TrieStage));
    memset(tree->stage_, 0, sizeof(struct TrieStage));
  }
  return tree->stage_;
}

static void StageEnsureTextCapacity(struct TrieStage *stage, size_t needed) {
  if (needed <= stage->text_capacity) {
    return;
  }
  size_t capacity = stage->text_capacity == 0 ? 256 : stage->text_capacity;
  while (capacity < needed) {
    capacity *= 2;
  }
  stage->text = (skchar_t *)ReallocOrAbort(
      stage->text, capacity * sizeof(skchar_t));
  stage->text_capacity = capacity;
}

static void StageEnsureWordCapacity(struct TrieStage *stage, size_t needed) {
  if (needed <= stage->word_capacity) {
    return;
  }
  size_t capacity = stage->word_capacity == 0 ? 64 : stage->word_capacity;
  while (capacity < needed) {
    capacity *= 2;
  }
  stage->words = (StageWord *)ReallocOrAbort(
      stage->words, capacity * sizeof(StageWord));
  stage->word_capacity = capacity;
}

static void StageFree(struct TrieStage *stage) {
  if (stage == NULL) {
    return;
  }
  free(stage->text);
  free(stage->words);
  free(stage);
}

static void StageAddWord(TrieTree *tree, const skchar_t *first,
                         size_t first_length, const skchar_t *second,
                         size_t second_length, const void *payload) {
  if (tree->finished_) {
    abort();
  }

  size_t length = first_length + second_length;
  if (length > (size_t)UINT32_MAX) {
    abort();
  }

  struct TrieStage *stage = StageEnsure(tree);
  if (stage->word_count >= (size_t)UINT32_MAX) {
    abort();
  }

  size_t needed = stage->text_size + length;
  StageEnsureTextCapacity(stage, needed);
  StageEnsureWordCapacity(stage, stage->word_count + 1);

  size_t offset = stage->text_size;
  if (first_length > 0) {
    memcpy(stage->text + offset, first, first_length * sizeof(skchar_t));
  }
  if (second_length > 0) {
    memcpy(stage->text + offset + first_length, second,
           second_length * sizeof(skchar_t));
  }
  if (tree->ignore_case_) {
    for (size_t i = 0; i < length; ++i) {
      stage->text[offset + i] = FoldChar(stage->text[offset + i]);
    }
  }
  stage->text_size = needed;

  StageWord *word = &stage->words[stage->word_count];
  word->data.offset = offset;
  word->length = (uint32_t)length;
  word->order = (uint32_t)stage->word_count;
  word->payload = payload;
  stage->word_count += 1;
}

static int CompareStageWord(const void *left, const void *right) {
  const StageWord *a = (const StageWord *)left;
  const StageWord *b = (const StageWord *)right;

  size_t common = a->length < b->length ? (size_t)a->length : (size_t)b->length;
  for (size_t i = 0; i < common; ++i) {
    if (a->data.text[i] < b->data.text[i]) {
      return -1;
    }
    if (a->data.text[i] > b->data.text[i]) {
      return 1;
    }
  }
  if (a->length < b->length) {
    return -1;
  }
  if (a->length > b->length) {
    return 1;
  }
  if (a->order < b->order) {
    return -1;
  }
  if (a->order > b->order) {
    return 1;
  }
  return 0;
}

static void BuildStackPush(BuildStack *stack, BuildFrame frame) {
  if (stack->count == stack->capacity) {
    size_t capacity = stack->capacity == 0 ? 64 : stack->capacity * 2;
    stack->frames = (BuildFrame *)ReallocOrAbort(
        stack->frames, capacity * sizeof(BuildFrame));
    stack->capacity = capacity;
  }
  stack->frames[stack->count] = frame;
  stack->count += 1;
}

void TrieTreeInit(TrieTree *tree, bool ignore_case) {
  memset(tree, 0, sizeof(*tree));
  tree->ignore_case_ = ignore_case;
}

void TrieTreeDestroy(TrieTree *tree) {
  free(tree->nodes_);
  free(tree->edge_keys_);
  free(tree->edge_children_);
  free(tree->root_table_);
  StageFree(tree->stage_);
  memset(tree, 0, sizeof(*tree));
}

bool TrieTreeIsEmpty(const TrieTree *tree) {
  if (tree->finished_) {
    return tree->nodes_[0].edge_count == 0;
  }
  return tree->stage_ == NULL || tree->stage_->text_size == 0;
}

void TrieTreeAddWord(TrieTree *tree, const skchar_t *buffer, size_t length,
                     const void *payload) {
  if (length == 0) {
    return;
  }
  StageAddWord(tree, buffer, length, NULL, 0, payload);
}

void TrieTreeAddWordWithPrefix(TrieTree *tree, skchar_t prefix,
                               const skchar_t *buffer, size_t length,
                               const void *payload) {
  if (length == 0) {
    return;
  }
  StageAddWord(tree, &prefix, 1, buffer, length, payload);
}

void TrieTreeFinishAdd(TrieTree *tree) {
  if (tree->finished_) {
    return;
  }

  struct TrieStage *stage = tree->stage_;
  size_t word_count = stage == NULL ? 0 : stage->word_count;

  if (word_count > 0) {
    for (size_t i = 0; i < word_count; ++i) {
      StageWord *word = &stage->words[i];
      word->data.text =
          stage->text == NULL ? NULL : stage->text + word->data.offset;
    }
    qsort(stage->words, word_count, sizeof(StageWord), CompareStageWord);
  }

  size_t nodes_total = 1;
  const StageWord *previous = NULL;
  for (size_t i = 0; i < word_count; ++i) {
    const StageWord *word = &stage->words[i];
    size_t common = 0;
    if (previous != NULL) {
      size_t limit = previous->length < word->length
                         ? (size_t)previous->length
                         : (size_t)word->length;
      while (common < limit &&
             previous->data.text[common] == word->data.text[common]) {
        common += 1;
      }
    }
    nodes_total += (size_t)word->length - common;
    previous = word;
  }
  if (nodes_total > (size_t)UINT32_MAX) {
    abort();
  }
  size_t edges_total = nodes_total - 1;

  tree->nodes_ =
      (struct TrieNode *)AllocOrAbort(nodes_total * sizeof(struct TrieNode));
  memset(tree->nodes_, 0, nodes_total * sizeof(struct TrieNode));

  if (edges_total > 0) {
    tree->edge_keys_ =
        (skchar_t *)AllocOrAbort(edges_total * sizeof(skchar_t));
    tree->edge_children_ =
        (uint32_t *)AllocOrAbort(edges_total * sizeof(uint32_t));
  } else {
    tree->edge_keys_ = NULL;
    tree->edge_children_ = NULL;
  }

  BuildStack stack = {0};
  BuildFrame root_frame = {0, 0, (uint32_t)word_count, 0};
  BuildStackPush(&stack, root_frame);

  uint32_t node_used = 1;
  uint32_t edge_used = 0;

  while (stack.count > 0) {
    stack.count -= 1;
    BuildFrame frame = stack.frames[stack.count];
    struct TrieNode *node = &tree->nodes_[frame.node];
    uint32_t lo = frame.lo;
    uint32_t hi = frame.hi;
    size_t depth = frame.depth;

    if (lo < hi && (size_t)stage->words[lo].length == depth) {
      node->is_word = true;
      node->payload = stage->words[lo].payload;
      while (lo < hi && (size_t)stage->words[lo].length == depth) {
        lo += 1;
      }
    }

    uint32_t group_count = 0;
    uint32_t cursor = lo;
    while (cursor < hi) {
      skchar_t key = stage->words[cursor].data.text[depth];
      group_count += 1;
      cursor += 1;
      while (cursor < hi && stage->words[cursor].data.text[depth] == key) {
        cursor += 1;
      }
    }
    if (group_count > UINT16_MAX) {
      abort();
    }

    node->edge_begin = edge_used;
    node->edge_count = (uint16_t)group_count;

    uint32_t child_index = node_used;
    node_used += group_count;
    uint32_t edge_index = edge_used;
    uint32_t group_start = lo;
    while (group_start < hi) {
      skchar_t key = stage->words[group_start].data.text[depth];
      uint32_t group_end = group_start + 1;
      while (group_end < hi &&
             stage->words[group_end].data.text[depth] == key) {
        group_end += 1;
      }
      tree->edge_keys_[edge_index] = key;
      tree->edge_children_[edge_index] = child_index;
      edge_index += 1;
      BuildFrame child_frame = {child_index, group_start, group_end, depth + 1};
      BuildStackPush(&stack, child_frame);
      child_index += 1;
      group_start = group_end;
    }
    edge_used += group_count;
  }

  free(stack.frames);

  if ((size_t)node_used != nodes_total || (size_t)edge_used != edges_total) {
    abort();
  }

#ifdef SKC_USE_UTF16
  if (tree->nodes_[0].edge_count >= kTrieRootTableThreshold) {
    tree->root_table_ =
        (uint32_t *)AllocOrAbort(kTrieRootTableSize * sizeof(uint32_t));
    memset(tree->root_table_, 0, kTrieRootTableSize * sizeof(uint32_t));
    uint32_t begin = tree->nodes_[0].edge_begin;
    uint32_t count = tree->nodes_[0].edge_count;
    for (uint32_t i = 0; i < count; ++i) {
      tree->root_table_[tree->edge_keys_[begin + i]] =
          tree->edge_children_[begin + i];
    }
  }
#endif

  StageFree(stage);
  tree->stage_ = NULL;
  tree->finished_ = true;
}

static uint32_t TrieNodeFindChild(const TrieTree *tree, uint32_t node_index,
                                  skchar_t key) {
  const struct TrieNode *node = &tree->nodes_[node_index];
  uint32_t begin = node->edge_begin;
  uint32_t count = node->edge_count;
  if (count == 0) {
    return 0;
  }

  const skchar_t *keys = tree->edge_keys_ + begin;
  if (count <= kTrieLinearThreshold) {
    for (uint32_t i = 0; i < count; ++i) {
      if (keys[i] == key) {
        return tree->edge_children_[begin + i];
      }
    }
    return 0;
  }

  uint32_t left = 0;
  uint32_t right = count;
  while (left < right) {
    uint32_t middle = left + (right - left) / 2;
    skchar_t middle_key = keys[middle];
    if (middle_key < key) {
      left = middle + 1;
    } else if (middle_key > key) {
      right = middle;
    } else {
      return tree->edge_children_[begin + middle];
    }
  }
  return 0;
}

static uint32_t TrieRootFind(const TrieTree *tree, skchar_t key) {
#ifdef SKC_USE_UTF16
  if (tree->root_table_ != NULL) {
    return tree->root_table_[key];
  }
#endif
  return TrieNodeFindChild(tree, 0, key);
}

bool TrieTreeSearchWord(const TrieTree *tree, TrieFound *found,
                        const skchar_t *buffer, size_t start_index,
                        size_t stop_index) {
  if (!tree->finished_) {
    return false;
  }

  size_t pos = start_index;
  while (pos < stop_index) {
    skchar_t key = buffer[pos];
    if (tree->ignore_case_) {
      key = FoldChar(key);
    }

    uint32_t node_index = TrieRootFind(tree, key);
    if (node_index == 0) {
      pos += 1;
      continue;
    }

    uint32_t last_node = 0;
    size_t last_stop = 0;
    size_t scan = pos + 1;
    const struct TrieNode *node = &tree->nodes_[node_index];
    if (node->is_word) {
      last_node = node_index;
      last_stop = scan;
    }

    while (scan < stop_index) {
      key = buffer[scan];
      if (tree->ignore_case_) {
        key = FoldChar(key);
      }
      uint32_t child = TrieNodeFindChild(tree, node_index, key);
      if (child == 0) {
        break;
      }
      node_index = child;
      scan += 1;
      node = &tree->nodes_[node_index];
      if (node->is_word) {
        last_node = node_index;
        last_stop = scan;
      }
    }

    if (last_node != 0) {
      found->start_index = pos;
      found->stop_index = last_stop;
      found->payload = tree->nodes_[last_node].payload;
      return true;
    }
    pos += 1;
  }
  return false;
}
