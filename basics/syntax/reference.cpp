#include <iostream>



void change_value_in_variable_by_it_reference(int& b, int new_value) {
    b = new_value;
};


int main() {


    int a = 1;
    int& b = a;  // reference

    std::cout << "Old value of `a` var is: " << a << "\n";  // 1

    change_value_in_variable_by_it_reference(b, 2);

    std::cout << "New value of `a` var is: " << a << "\n";  // 2

    // it works!!!!!

    return 0;
};
