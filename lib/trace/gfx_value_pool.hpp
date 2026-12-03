#pragma once
// Bounded per-thread recycling for short-lived trace model nodes. Values still
// have their normal destructors/lifetimes; blobs and referenced memory are not
// recycled until the upstream model releases them.
#include <cstdlib>
#include <new>
namespace gfxpool {
struct alignas(16) Node { Node* next; unsigned bucket; };
struct Cache {
    Node* free[16]{};unsigned count[16]{};
    ~Cache(){for(auto* head:free)while(head){auto* next=head->next;std::free(head);head=next;}}
};
inline bool enabled(){static const bool value=std::getenv("GFX_GLES_VALUE_POOL")!=nullptr;return value;}
inline Cache& cache(){static thread_local Cache value;return value;}
inline void* allocate(size_t size){
    if(!enabled())return ::operator new(size);
    if(size>size_t(-1)-sizeof(Node)-15)std::abort();
    const auto bucket=(size+15)/16-1;Node* node=nullptr;
    if(bucket<16){auto& c=cache();node=c.free[bucket];if(node){c.free[bucket]=node->next;--c.count[bucket];}}
    if(!node){node=static_cast<Node*>(std::malloc(sizeof(Node)+(bucket+1)*16));if(!node)std::abort();node->bucket=unsigned(bucket);}
    return node+1;
}
inline void release(void* pointer){
    if(!pointer)return;if(!enabled()){::operator delete(pointer);return;}
    auto* node=static_cast<Node*>(pointer)-1;const auto bucket=node->bucket;
    if(bucket<16){auto& c=cache();if(c.count[bucket]<4096){node->next=c.free[bucket];c.free[bucket]=node;++c.count[bucket];return;}}
    std::free(node);
}
template<class T> struct Allocator {
    static_assert(alignof(T)<=16,"Trace pooling supports ordinary trace model alignment");
    using value_type=T;
    Allocator()=default;
    template<class U> Allocator(const Allocator<U>&){}
    T* allocate(size_t count){if(count>size_t(-1)/sizeof(T))std::abort();return static_cast<T*>(gfxpool::allocate(count*sizeof(T)));}
    void deallocate(T* pointer,size_t){gfxpool::release(pointer);}
    template<class U> bool operator==(const Allocator<U>&)const{return true;}
    template<class U> bool operator!=(const Allocator<U>&)const{return false;}
};
}
