// g++  print.cpp -o print

#include <iostream>               // подключаем заголовочный файл iostream
 
int main()                          // определяем функцию main
{                                   // начало функции
    std::cout << "Привет мир!" << "\n";     // выводим строку на консоль

    int age = 20;
    std::cout << "Age is " << age << "\n";

    return 0;                       // выходим из функции
}       