#include "hashtable.h"
#include <assert.h>
#include <stdlib.h>     // calloc(), free()

static void hm_help_rehashing(HMap* hmap);

// Hashtables for Redis

// Two Phases
// 1. Fixed-size hashtable with intrusive linked lists.
// 2. Resizable hashtables with progressive rehashing.

// Phase 1
// // Step 1: Define the intrusive list node
// struct HNode{
//     HNode* next = NULL;
//     uint64_t hcode = 0; //hash value
// };

// // Step 2: Define the fixed-size hashtable
// struct HTable{
//     HNode** tab = NULL; //array of slot
//     size_t mask = 0; //power of 2 array size, 2^n-1
//     size_t size = 0; //number of keys
// };

static void h_init(HTable* htab, size_t n){      // n is array size
    assert(n > 0 && (((n-1) & n) == 0)); // n must be power of 2
    htab->tab = (HNode**)calloc(n, sizeof(HNode*));
    htab->mask = n-1;
    htab->size = 0;
};

// Step 3: Linked list insertion
static void h_insert(HTable* htab, HNode* node){
    size_t pos = htab->mask & node->hcode;
    HNode* next = htab->tab[pos];
    node->next = next;
    htab->tab[pos] = node;
    htab->size++;
}

// Step 4: Hashtable lookup
static HNode ** h_lookup(HTable* htable, HNode* key, bool (*eq)(HNode* , HNode*)){
    if (!htable->tab){
        return NULL;
    }

    size_t pos = htable->mask & key->hcode;
    HNode** from = &htable->tab[pos];
    for(HNode* cur; (cur = *from) != NULL; from = &cur->next){ // from is the address of target's last node's next, meaning the address of A->next when B is target node
        if(cur->hcode == key->hcode && eq(cur, key)){ //Why not return `cur`? This is for deletion.
            return from;
        }
    }
    return NULL;
}

// Step 5: Hashtable deletion
static HNode* h_detach(HTable* htab, HNode** from){
    HNode *node = *from; // target node address
    *from = node->next;
    htab->size--;
    return node;
}

// Phase 2
// // Step 6: Define the hashtable interfaces
// struct HMap{
//     HTable newer;
//     HTable older;
//     size_t migrate_pos = 0;
// };

// HNode * hm_lookup(HMap* hmap, HNode* key, bool (*eq)(HNode*, HNode*));
// void hm_insert(HMap* hmap, HNode* key);
// HNode * hm_delete(HMap* hmap, HNode* key, bool (*eq)(HNode*, HNode*));

// Step 7: Deal with 2 hashtables during rehashing
static void hm_trigger_rehashing(HMap* hmap){
    hmap->older = hmap->newer;
    h_init(&hmap->newer, (hmap->newer.mask+1)*2);
    hmap->migrate_pos = 0;
}

HNode* hm_lookup(HMap* hmap, HNode* key, bool (*eq)(HNode*, HNode*)){
    hm_help_rehashing(hmap);
    HNode **from = h_lookup(&hmap->newer, key, eq);
    if (!from){
        from = h_lookup(&hmap->older, key, eq);
    }
    return from ? *from : NULL;
}

HNode* hm_delete(HMap* hmap, HNode* key, bool (*eq)(HNode*, HNode*)){
    hm_help_rehashing(hmap);
    if(HNode **from = h_lookup(&hmap->newer, key, eq)){
        return h_detach(&hmap->newer, from);
    }
    if(HNode **from = h_lookup(&hmap->older, key, eq)){
        return h_detach(&hmap->older, from);
    }
    return NULL;
}

// Step 8: Trigger rehashing by the load factor
const size_t k_max_load_factor = 8;

void hm_insert(HMap* hmap, HNode* node){
    if(!hmap->newer.tab){
        h_init(&hmap->newer, 4);
    }
    h_insert(&hmap->newer, node); // insert to newer table
    if(!hmap->older.tab){ // not in resizing
        size_t threshold = (hmap->newer.mask + 1) * k_max_load_factor;
        if(threshold <= hmap->newer.size){
            hm_trigger_rehashing(hmap);
        }
    }
    hm_help_rehashing(hmap); // migrate some keys
}

// Step 9: Progressively rehashing
const size_t k_rehashing_work = 128;
static void hm_help_rehashing(HMap* hmap){
    size_t nwork = 0;
    while(nwork < k_rehashing_work && hmap->older.size > 0){
        // find a non-empty slot
        HNode** from = &hmap->older.tab[hmap->migrate_pos];
        if (!*from){
            hmap->migrate_pos++;
            continue; //empty slot
        }
        // move the first list item to the newer table
        h_insert(&hmap->newer, h_detach(&hmap->older, from));
        nwork++;
    }
    // discard the older table if done
    if(hmap->older.size == 0 && hmap->older.tab){
        free(hmap->older.tab);
        hmap->older = HTable{};
    }
}