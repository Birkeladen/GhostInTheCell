#include <iostream>
#include <cmath>

int main() {
    const float twoPi = 2.0f * 3.14159265359f;
    
    std::cout << "Testing saw wave formula:\n";
    for (int i = 0; i < 10; i++) {
        float angle = (i / 10.0f) * twoPi;
        float saw = 2.0f * (angle / twoPi) - 1.0f;
        std::cout << "angle=" << angle << " saw=" << saw << "\n";
    }
    
    return 0;
}
