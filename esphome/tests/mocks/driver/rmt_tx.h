#pragma once
#include <cstdint>

typedef struct {
  union {
    struct {
      uint32_t duration0 : 15;
      uint32_t level0 : 1;
      uint32_t duration1 : 15;
      uint32_t level1 : 1;
    };
    uint32_t val;
  };
} rmt_symbol_word_t;

typedef void *rmt_channel_handle_t;
