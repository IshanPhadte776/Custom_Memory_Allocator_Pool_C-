// #include <iostream>
// #include <memory_resource>
// #include <list> // Swapping vector for list
// #include <chrono>
// #include <numeric>
// #include <string>
// #include "customAllocator.cpp"


// #include <vector>
// #include <thread>


// // Benchmark specifically for node-based containers
// void benchmark_list_performance(std::pmr::memory_resource* res, const std::string& label, int iterations) {
//     auto start = std::chrono::high_resolution_clock::now();

//     for (int i = 0; i < iterations; i++) {
//         // A list allocates a small Node for every single element
//         // These Nodes are all the same size, which is perfect for our Pool
//         std::pmr::list<int> myList(res);
        
//         for (int j = 0; j < 1000; j++) {
//             myList.push_back(j);
//         }
//         // Total allocations per iteration: 100 small identical blocks
//     }

//     auto end = std::chrono::high_resolution_clock::now();
//     std::chrono::duration<double> elapsed = end - start;
//     std::cout << "[" << label << "] Total time: " << elapsed.count() << "s\n";
// }

// int main() {
//     // Standard list nodes are usually: 3 pointers (next, prev, data)
//     // On 64-bit, that's roughly 24-32 bytes.
//     // Let's make our pool blocks 32 bytes to be safe.
//     const int numBlocks = 200000;
//     const int blockSize = 32; 

//     std::cout << "Initializing Pool for List Nodes...\n";
//     SimplePoolResource myPool(numBlocks, blockSize);
    
//     const int iterations = 1000; // Total iterations

//     std::cout << "Starting List Benchmarks...\n";

//     // TEST 1: Speed Comparison
//     // You will likely see the Custom Pool CRUSH the Standard Heap here.
//     benchmark_list_performance(std::pmr::new_delete_resource(), "Standard Heap", iterations);
//     benchmark_list_performance(&myPool, "Custom Pool", iterations);

//     // TEST 2: Locality Test
//     // Notice how the addresses are exactly 'blockSize' apart
//     std::cout << "\n--- Locality Test ---\n";
//     std::pmr::list<int> localityList(&myPool);
//     for(int i = 0; i < 5; ++i) {
//         localityList.push_back(i);
//         // We look at the address of the element. 
//         // Note: The actual Node address is slightly before the element address.
//         std::cout << "Element " << i << " address: " << &localityList.back() << "\n";
//     }

//     return 0;
// }

#include <iostream>
#include <memory_resource>
#include <list> // Swapping vector for list
#include <chrono>
#include <numeric>
#include <string>
#include <iomanip>
#include <set>
#include <map>
#include "customAllocator.cpp"


#include <vector>
#include <thread>


// Reusing your run_test logic but returning the duration instead of printing it
template <typename Container>
double get_test_duration(std::pmr::memory_resource* res, int count) {
    auto start = std::chrono::high_resolution_clock::now();
    {
        Container c(res);
        for (int i = 0; i < count; ++i) {
            if constexpr (std::is_same_v<Container, std::pmr::map<int, int>>) {
                c[i] = i;
            } else {
                c.insert(c.end(), i); 
            }
        }
    }
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff = end - start;
    return diff.count();
}

int main() {
    const int numBlocks = 300000;
    const int blockSize = 64; 
    const int elements = 50000;
    const int trials = 50;

    SimplePoolResource myPool(numBlocks, blockSize);

    auto run_suite = [&](std::pmr::memory_resource* res, const std::string& label) {
        double listTotal = 0, setTotal = 0, mapTotal = 0;
        
        for(int i = 0; i < trials; ++i) {
            listTotal += get_test_duration<std::pmr::list<int>>(res, elements);
            setTotal  += get_test_duration<std::pmr::set<int>>(res, elements);
            mapTotal  += get_test_duration<std::pmr::map<int, int>>(res, elements);
        }
        
        return std::vector<double>{listTotal / trials, setTotal / trials, mapTotal / trials};
    };

    std::cout << "Starting 50-trial benchmark (this may take a moment)...\n";

    std::vector<double> heapAverages = run_suite(std::pmr::new_delete_resource(), "Heap");
    std::vector<double> poolAverages = run_suite(&myPool, "Pool");

    std::vector<std::string> names = {"std::list", "std::set ", "std::map "};

    std::cout << "\n" << std::setw(15) << "Data Structure" 
              << std::setw(15) << "Heap Avg (s)" 
              << std::setw(15) << "Pool Avg (s)" 
              << std::setw(20) << "Speed Increase (%)" << "\n";
    std::cout << std::string(65, '-') << "\n";

    for (int i = 0; i < 3; ++i) {
        // Speed increase formula: ((Old - New) / Old) * 100
        double increase = ((heapAverages[i] - poolAverages[i]) / heapAverages[i]) * 100.0;
        
        std::cout << std::setw(15) << names[i]
                  << std::setw(15) << std::fixed << std::setprecision(6) << heapAverages[i]
                  << std::setw(15) << poolAverages[i]
                  << std::setw(19) << std::setprecision(2) << increase << "%\n";
    }

    return 0;
}