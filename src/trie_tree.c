#include "trie_tree.h"

#include <stdlib.h>

#define kTrieLinearThreshold 16
#define kTrieRootLinearThreshold 128

typedef struct TrieChild {
  skchar_t key;
  struct TrieNode *node;
} TrieChild;

struct TrieNode {
  bool is_word;
  uint16_t skip;
  uint16_t length;
  const void *payload;
  TrieChild *children;
  size_t child_count;
  size_t child_capacity;
};

typedef struct TrieNodeStack {
  struct TrieNode **nodes;
  size_t count;
  size_t capacity;
} TrieNodeStack;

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

static struct TrieNode *TrieNodeNew(void) {
  struct TrieNode *node = (struct TrieNode *)AllocOrAbort(sizeof(*node));
  node->is_word = false;
  node->skip = 0;
  node->length = 0;
  node->payload = NULL;
  node->children = NULL;
  node->child_count = 0;
  node->child_capacity = 0;
  return node;
}

static void TrieNodeDestroy(struct TrieNode *node) {
  free(node->children);
  free(node);
}

static skchar_t FoldChar(skchar_t ch) {
  if (ch >= 'A' && ch <= 'Z') {
    return (skchar_t)(ch + ('a' - 'A'));
  }
  return ch;
}

static struct TrieNode *TrieNodeFindChild(const struct TrieNode *node,
                                          skchar_t key, bool sorted,
                                          size_t linear_threshold) {
  if (sorted && node->child_count > linear_threshold) {
    size_t left = 0;
    size_t right = node->child_count;
    while (left < right) {
      size_t middle = left + (right - left) / 2;
      skchar_t middle_key = node->children[middle].key;
      if (middle_key < key) {
        left = middle + 1;
      } else if (middle_key > key) {
        right = middle;
      } else {
        return node->children[middle].node;
      }
    }
    return NULL;
  }

  for (size_t i = 0; i < node->child_count; ++i) {
    if (node->children[i].key == key) {
      return node->children[i].node;
    }
  }
  return NULL;
}

static struct TrieNode *TrieNodeGetOrAddChild(struct TrieNode *node,
                                              skchar_t key,
                                              bool ignore_case) {
  if (ignore_case) {
    key = FoldChar(key);
  }

  struct TrieNode *child = TrieNodeFindChild(node, key, false, 0);
  if (child != NULL) {
    return child;
  }

  child = TrieNodeNew();
  if (node->child_count == node->child_capacity) {
    size_t capacity =
        node->child_capacity == 0 ? 1 : node->child_capacity * 2;
    node->children = (TrieChild *)ReallocOrAbort(
        node->children, capacity * sizeof(TrieChild));
    node->child_capacity = capacity;
  }
  node->children[node->child_count].key = key;
  node->children[node->child_count].node = child;
  node->child_count += 1;
  return child;
}

static int CompareTrieChild(const void *left, const void *right) {
  skchar_t left_key = ((const TrieChild *)left)->key;
  skchar_t right_key = ((const TrieChild *)right)->key;
  if (left_key < right_key) {
    return -1;
  }
  if (left_key > right_key) {
    return 1;
  }
  return 0;
}

static void TrieNodeSortChildren(struct TrieNode *node) {
  if (node->child_count > kTrieLinearThreshold) {
    qsort(node->children, node->child_count, sizeof(TrieChild),
          CompareTrieChild);
  }
}

static void TrieNodeStackPush(TrieNodeStack *stack, struct TrieNode *node) {
  if (stack->count == stack->capacity) {
    size_t capacity = stack->capacity == 0 ? 16 : stack->capacity * 2;
    stack->nodes = (struct TrieNode **)ReallocOrAbort(
        stack->nodes, capacity * sizeof(struct TrieNode *));
    stack->capacity = capacity;
  }
  stack->nodes[stack->count] = node;
  stack->count += 1;
}

static struct TrieNode *TrieNodeStackPop(TrieNodeStack *stack) {
  stack->count -= 1;
  return stack->nodes[stack->count];
}

void TrieTreeInit(TrieTree *tree, bool ignore_case) {
  tree->root_ = TrieNodeNew();
  tree->ignore_case_ = ignore_case;
}

void TrieTreeDestroy(TrieTree *tree) {
  if (tree->root_ == NULL) {
    return;
  }

  TrieNodeStack stack = {0};
  for (size_t i = 0; i < tree->root_->child_count; ++i) {
    TrieNodeStackPush(&stack, tree->root_->children[i].node);
  }
  TrieNodeDestroy(tree->root_);
  tree->root_ = NULL;

  while (stack.count > 0) {
    struct TrieNode *node = TrieNodeStackPop(&stack);
    for (size_t i = 0; i < node->child_count; ++i) {
      TrieNodeStackPush(&stack, node->children[i].node);
    }
    TrieNodeDestroy(node);
  }

  free(stack.nodes);
}

bool TrieTreeIsEmpty(const TrieTree *tree) {
  return tree->root_->child_count == 0;
}

static void InsertWord(TrieTree *tree, struct TrieNode *node,
                       const skchar_t *buffer, size_t length,
                       size_t extra_length, const void *payload) {
  struct TrieNode *cursor = node;
  for (size_t i = 0; i < length; ++i) {
    cursor = TrieNodeGetOrAddChild(cursor, buffer[i], tree->ignore_case_);
  }

  if (!cursor->is_word) {
    cursor->is_word = true;
    cursor->length = (uint16_t)(length + extra_length);
    cursor->payload = payload;
  }
}

void TrieTreeAddWord(TrieTree *tree, const skchar_t *buffer, size_t length,
                     const void *payload) {
  InsertWord(tree, tree->root_, buffer, length, 0, payload);
}

void TrieTreeAddWordWithPrefix(TrieTree *tree, skchar_t prefix,
                               const skchar_t *buffer, size_t length,
                               const void *payload) {
  struct TrieNode *node =
      TrieNodeGetOrAddChild(tree->root_, prefix, tree->ignore_case_);
  InsertWord(tree, node, buffer, length, 1, payload);
}

void TrieTreeFinishAdd(TrieTree *tree) {
  TrieNodeStack stack = {0};
  TrieNodeSortChildren(tree->root_);

  for (size_t i = 0; i < tree->root_->child_count; ++i) {
    struct TrieNode *node = tree->root_->children[i].node;
    node->skip = 1;
    TrieNodeStackPush(&stack, node);
  }

  while (stack.count > 0) {
    struct TrieNode *node = TrieNodeStackPop(&stack);
    for (size_t i = 0; i < node->child_count; ++i) {
      TrieChild *child_entry = &node->children[i];
      struct TrieNode *child = child_entry->node;
      if (TrieNodeFindChild(tree->root_, child_entry->key, true,
                            kTrieRootLinearThreshold) != NULL) {
        child->skip = 1;
      } else {
        child->skip = (uint16_t)(node->skip + 1);
      }
      TrieNodeStackPush(&stack, child);
    }
    TrieNodeSortChildren(node);
  }

  free(stack.nodes);
}

bool TrieTreeSearchWord(const TrieTree *tree, TrieFound *found,
                        const skchar_t *buffer, size_t start_index,
                        size_t stop_index) {
  struct TrieNode *cursor = tree->root_;
  struct TrieNode *last_match = NULL;
  size_t pos = start_index;
  size_t save_pos = pos;
  size_t save_skip = 1;

  while (pos < stop_index) {
    skchar_t key = buffer[pos];
    if (tree->ignore_case_) {
      key = FoldChar(key);
    }

    struct TrieNode *child =
        TrieNodeFindChild(cursor, key, true, kTrieLinearThreshold);
    if (child != NULL) {
      pos += 1;
      cursor = child;
      save_skip = child->skip;
      if (child->is_word) {
        last_match = child;
      }
    } else {
      if (last_match != NULL) {
        break;
      }
      cursor = tree->root_;
      pos = save_pos + save_skip;
      save_pos = pos;
      save_skip = 1;
    }
  }

  if (last_match == NULL) {
    return false;
  }

  found->start_index = save_pos;
  found->stop_index = save_pos + last_match->length;
  found->payload = last_match->payload;
  return true;
}
