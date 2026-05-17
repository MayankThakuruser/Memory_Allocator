#include <iostream>
#include <sys/mman.h>

using namespace std;

struct Header {
    size_t size;
    bool is_free;
    Header* next;
};
void print_heap(char* base, size_t total_size) {
    char* current = base;
    int block_num = 1;
    while (current < base + total_size) {
        Header* h = (Header*)current;
        cout << "Block " << block_num << " — size: " << h->size << ", free: " << h->is_free << endl;
        current = current + sizeof(Header) + h->size;
        block_num++;
    }
}

void* my_malloc(char* base, size_t size)
{
    Header* h = (Header*)base; ;
    if (h->is_free && h->size >= size)
    {
        Header* temp_header = (Header*)(base + sizeof(Header) + size);
        temp_header -> size = h -> size - size - sizeof(Header);
        temp_header -> is_free = 1;
        h-> size = size ;
        h -> is_free = 0;
        return base + sizeof(Header);
    }
    return nullptr;
}

int main() {
    void* slab = mmap(nullptr, 256, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    if (slab == MAP_FAILED) {
        std::cout << "mmap failed" << std::endl;
        return 1;
    }

    char* base = (char*)slab;

    Header* h = (Header*)base;
    h->size = 256 - sizeof(Header);
    h->is_free = true;
    h->next = nullptr;

  cout << "Before malloc:" << endl;
    print_heap(base, 256);

    void* ptr = my_malloc(base, 50);

    cout << "After malloc:" << endl;
    print_heap(base, 256);

    munmap(slab, 256);
    return 0;;
}
