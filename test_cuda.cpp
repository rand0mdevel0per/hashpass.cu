#include <iostream>
#include "argon2-cuda/globalcontext.h"

int main() {
    try {
        std::cout << "Creating GlobalContext..." << std::endl;
        argon2::cuda::GlobalContext global;
        auto& devices = global.getAllDevices();
        std::cout << "Found " << devices.size() << " CUDA device(s)" << std::endl;
        
        for (size_t i = 0; i < devices.size(); i++) {
            std::cout << "Device " << i << ": " << devices[i].getName() << std::endl;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
