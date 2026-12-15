#pragma once
#define MALLOC_CAP_8BIT 0
inline unsigned heap_caps_get_free_size(int){return 100000;}
inline unsigned heap_caps_get_minimum_free_size(int){return 90000;}
inline unsigned heap_caps_get_largest_free_block(int){return 80000;}
