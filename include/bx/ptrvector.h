#ifndef BX_PTRVECTOR_H
#define BX_PTRVECTOR_H

#include "bx/memory.h"              // operator_delete, cMemMan_free

template <class _Tp> struct vector;

extern "C" void* func_0041610C(void* dst, const void* src, unsigned int size);   // memmove

// g++ 2.95's vector with EA's BXAllocator, as far as the online code needs it. Not for a unit that includes
// <vector>. Its methods use begin() and end(), references, because retail's code only follows from those.
//
// vector::_M_insert_aux, which makes room, is a function of its own for each element type: who declares a vector<T*>
// says which with an overload of vector_insertAux().
template <class _Tp>
struct vector {
    int _M_data_allocator;          // 0x0 the BXAllocator, one word that nothing uses
    _Tp* _M_start;                  // 0x4
    _Tp* _M_finish;                 // 0x8
    _Tp* _M_end_of_storage;         // 0xC

    vector()
    {
        begin() = 0;
        end() = 0;
        endOfStorage() = 0;
    }
    ~vector() { freeStorage(_M_start, endOfStorage() - begin()); }

    _Tp*& begin() { return _M_start; }
    _Tp*& end() { return _M_finish; }
    _Tp*& endOfStorage() { return _M_end_of_storage; }
    unsigned int size() { return end() - begin(); }
    _Tp& operator[](unsigned int i) { return *(begin() + i); }
    _Tp& back() { return *(end() - 1); }
    void pop_back() { end()--; }

    void push_back(const _Tp& x)
    {
        if (end() != endOfStorage()) {
            construct(_M_finish, x);
            ++end();
        } else {
            vector_insertAux(this, end(), x);
        }
    }

    void erase(_Tp* pos)
    {
        if (pos + 1 != end()) {
            copy(pos + 1, _M_finish, pos);
        }
        --end();
    }

    static void construct(_Tp* p, const _Tp& x)
    {
        if (p != 0) {
            *p = x;
        }
    }

    static _Tp* copy(_Tp* first, _Tp* last, _Tp* result)
    {
        func_0041610C(result, first, (last - first) * sizeof(_Tp));
        return result + (last - first);
    }

    void erase(_Tp* first, _Tp* last)
    {
        copy(last, _M_finish, first);
        end() -= last - first;
    }

    // BXAllocator's way back: one element has a block of its own size.
    static void freeStorage(_Tp* storage, int size)
    {
        if (storage != 0) {
            if (size == 1) {
                operator_delete((int*)storage);
            } else {
                cMemMan_free(storage);
            }
        }
    }
};

#endif
