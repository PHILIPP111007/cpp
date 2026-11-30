#include <iostream>
 
int main() {
    int age;
    double weight;
    std::cout << "Input age: ";
    std::cin >> age;
    std::cout << "Input weight: ";
    std::cin >> weight;
    std::cout << "Age: " << age << "\t Weight: " << weight << std::endl;

    std::cin >> age >> weight;
    std::cout << "Age: " << age << "\t Weight: " << weight << std::endl;
}