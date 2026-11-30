#include <iostream>

int main() {

    // boolean
    const bool True = true;
    bool False = false;

    // ints
    char n1 = 127;
    unsigned char n2 = 255;

    short n3 = 32767;
    unsigned short n4 = 65535;

    int n5 = 2147483647;
    std::cout << "sizeof(int) = " << sizeof(n5) << "\n";
    unsigned int n6 = 4294967295;

    long n7 = 2147483647;
    unsigned long n8 = 4294967295;

    long long n9 = 9223372036854775807;
    unsigned long long n10 = 1844674407370955161;

    // 2
    int num2 = 0b10101;
    std::cout << num2 << "\n";

    // 8
    int num8 = 027;

    // 16
    int num16 = 0xffff;

    // floats
    float n11 = 3E10;
    std::cout << n11 << "\n";

    double n12 = 3E-11;
    std::cout << n12 << "\n";



    return 0;
}