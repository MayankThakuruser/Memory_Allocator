#include <iostream>
#include <unistd.h>

using namespace std;

struct Header
{
    size_t size;
    bool is_free;
    Header* next;
};
Header* head = NULL;

Header* request_access(size_t size){
    size_t total_size = sizeof(Header) + size;

    void* block = sbrk(total_size);

    if (block == (void*)-1)
    {
        return nullptr;
    }
   Header* header = reinterpret_cast<Header*>(block);

    return header;
}
int main()
{

}
// Created by PC on 02-05-2026.
//
