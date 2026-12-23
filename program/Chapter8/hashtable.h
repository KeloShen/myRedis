#ifndef HASHTABLE_H
#define HASHTABLE_H
#include <stddef.h>
#include <stdint.h>

// Step 1: Define the intrusive list node
struct HNode{
    HNode* next = NULL;
    uint64_t hcode = 0; //hash value
};

// Step 2: Define the fixed-size hashtable
struct HTable{
    HNode** tab = NULL; //array of slot
    size_t mask = 0; //power of 2 array size, 2^n-1
    size_t size = 0; //number of keys
};

// Step 6: Define the hashtable interfaces
struct HMap{
    HTable newer;
    HTable older;
    size_t migrate_pos = 0;
};

HNode * hm_lookup(HMap* hmap, HNode* key, bool (*eq)(HNode*, HNode*));
void hm_insert(HMap* hmap, HNode* key);
HNode * hm_delete(HMap* hmap, HNode* key, bool (*eq)(HNode*, HNode*));
void   hm_clear(HMap *hmap);
size_t hm_size(HMap *hmap);


#endif