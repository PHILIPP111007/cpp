// g++  print.cpp -o print

#include <iostream>               // подключаем заголовочный файл iostream
 
int main()                          // определяем функцию main
{                                   // начало функции
    std::cout << "Привет мир!" << "\n";     // выводим строку на консоль

    int age = 20;
    std::cout << "Age is " << age << "\n";

    std::cout << "hello" << std::endl;  // std::endl -> \n

    // почему-то не работает этот код - 2 последующие строчки
    setlocale(LC_ALL, "");
    std::wcout << L"Привет мир!" << std::endl;

    return 0;                       // выходим из функции
}