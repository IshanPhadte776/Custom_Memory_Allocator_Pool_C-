//Has the pmr (polymorphic allocation) library in here
//Before in order to enable dynamically changing the allocator (polymorphic allocation), The type of the container std::vector<int>would have to be changed 
//This was added in C++ 17 to
#include <memory_resource>
//building blocks for memory management, has stuff like nullptr, size_t, std::byte
#include <cstddef>

#include <iostream>

//Classes default to private inheritance, so we have to specify that we want to publicly inherit from the memory_resource class
class SimplePoolResource: public std::pmr::memory_resource {

private:
    //Free List portion required to find the next portion of free memory quickly without having to search through the entire pool
    struct Node {
        Node* next;
    };
    //Size of the pool of memory that we will be managing
    //Memory address of the pool of memory that we will be managing
    void* m_pool = nullptr;

    //Pointer to the head of the memory pool
    Node* headOfPool = nullptr;

    size_t blockSize;

public:
        // Constructor with fixes for alignment and block sizing
    SimplePoolResource(size_t numOfBlocks, size_t requestedBlockSize) {
        
        // 1. Minimum Size Check:
        // A block MUST be at least the size of a pointer (sizeof(Node)), 
        // otherwise, the 'next' pointer will overflow into the next block's space.
        blockSize = std::max(requestedBlockSize, sizeof(Node));

        // 2. Alignment Fix:
        // We round up to the nearest 8 bytes. Modern CPUs (and glibc) expect 
        // memory blocks to start on addresses divisible by 8 or 16.
        // The bitwise trick (x + 7) & ~7 rounds up to the next multiple of 8.
        blockSize = (blockSize + 7) & ~7;

        // 3. Global Allocation:
        // We use our corrected 'm_blockSize' to ensure we allocate enough total memory.
        // Using 'requestedBlockSize' here was likely causing your heap corruption!
        m_pool = ::operator new(numOfBlocks * blockSize);

        // 4. Pointer Setup:
        // static_cast to char* (or std::byte*) allows us to move 'm_blockSize' bytes 
        // at a time. void* doesn't allow addition.
        char* ptr = static_cast<char*>(m_pool);

        // 5. Build the Free List:
        // We carve the giant slab into individual blocks.
        for (size_t i = 0; i < numOfBlocks; i++) {
            // reinterpret_cast tells the compiler: "Treat these bytes as a Node structure"
            Node* newNode = reinterpret_cast<Node*>(ptr);
            
            // Push this new node onto the front of our 'stack' (the free list)
            newNode->next = headOfPool;
            headOfPool = newNode;
            
            // CRITICAL: Move the pointer by our ALIGNED m_blockSize, not the original size
            ptr += blockSize;
        }
        
        std::cout << "Pool created. Block size: " << blockSize << " bytes.\n";
    };

    ~SimplePoolResource() {
        std::cout<< "Destroying SimplePoolResource and freeing memory pool" << std::endl;
        ::operator delete(m_pool);
    };

protected:
    //Overriding the do_allocate function from the memory_resource class to allocate

    //provide the number of bytes for the element (int = 4, char = 1, etc) and the alignment of the element (int = 4, char = 1, etc)
    //alighment is for alignment requires (int must start at an address that is a multiple of 4, char can start at any address)
    void* do_allocate(size_t bytes, size_t alignment) override {



        if (headOfPool == nullptr) {
            std::cerr << "CRITICAL ERROR: Pool is empty or uninitialized!\n";
            throw std::bad_alloc(); 
        }


        Node* currentHead = headOfPool;
        //Move the head of the free list to the next node in the list, effectively "popping" the current head off the free list and making it unavailable for future allocations until it is deallocated
        headOfPool = headOfPool -> next;
        
        //Return the "head" memory address as a void pointer so that it can be used to store any type of data (int, char, etc) and the caller can cast it to the appropriate type
        return static_cast<void*>(currentHead);

    }

    void do_deallocate(void* p, size_t bytes, size_t alignment) override {
        if (!p) return; // Standard behavior: deallocating null is a no-op
        Node* newHead = static_cast<Node*>(p);
        newHead->next=headOfPool;
        headOfPool = newHead;
    }

    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        //We are checking if the other memory resource is the same as this memory resource by comparing their addresses
        return this == &other;
    }

};


