// ============================================================================
// unicode_string.cpp — изменяемый Unicode-String (лучше Python-строки!):
//   u[0] = U'П';           — замена символа по индексу (в Python запрещено!)
//   u.size()               — число КОДПОИНТОВ, а не байт
//   u.substr(0, 4)         — срез в символах
//   u.erase(0, 1)          — удаление символа
//   for (char32_t c : u)   — итерация по кодпоинтам
//
// Без сторонних библиотек: UTF-8 decode/encode написаны здесь (~40 строк).
//
// КЛЮЧЕВАЯ ПРОБЛЕМА И РЕШЕНИЕ:
// UTF-8 — переменная ширина (1–4 байта на символ). Поэтому s[i] НЕ МОЖЕТ
// вернуть char32_t& — ссылки на «символ внутри строки» физически нет:
// замена 2-байтовой «п» на 4-байтовый emoji должна СДВИНУТЬ остальную строку.
// Решение — прокси-класс CharProxy: s[i] возвращает «окно» на байтовую
// позицию, а operator=(char32_t) перезаписывает диапазон байтов.
// Так устроены mutable-view обёртки в настоящих движках.
//
// ЧЕСТНЫЕ ОГРАНИЧЕНИЯ (что здесь НЕ реализовано и почему):
// 1) Кодпоинт != графема. «ё» как e + U+0301 (combining accent) — 2 кодпоинта,
//    но 1 видимый символ. Семья emoji 👨‍👩‍👧 — куча кодпоинтов с ZWJ.
//    Полноценная сегментация графем требует таблиц Unicode (ICU).
// 2) Индексация s[i] — O(n) по байтам: чтобы найти i-й символ, декодируем
//    с начала. Python (PEP 393) хранит строки в 1/2/4-байтовом представлении
//    и индексирует за O(1). Оптимизация для нас: кэшировать вектор смещений.
//
// Компиляция: make run FILE=experiments/unicode_string.cpp OUTPUT=ustring
// ============================================================================

#include <iostream>
#include <string>
#include <string_view>
#include <cstddef>

class UString {
    std::string bytes_;   // внутри — всегда UTF-8 (или U+FFFD на битых байтах)

public:
    static constexpr char32_t REPLACEMENT = 0xFFFD; // '�' для невалидных байт

    // ------------------------------------------------------------------------
    // 1. UTF-8 декодер: из байтовой строки в кодпоинт
    // ------------------------------------------------------------------------
    // Структура UTF-8 (по lead-байту определяется длина, остальные — 10xxxxxx):
    //   0xxxxxxx                        → 1 байт  (ASCII: 0..0x7F)
    //   110xxxxx 10xxxxxx               → 2 байта (до 0x7FF; кириллица здесь)
    //   1110xxxx 10xxxxxx 10xxxxxx      → 3 байта (до 0xFFFF; иероглифы)
    //   11110xxx 10xxxxxx 10xxxxxx ...  → 4 байта (до 0x10FFFF; emoji)
    // Кодируется как: убрать префиксные биты из lead-байта и склеить по 6 бит
    // из каждого continuation-байта.
    static char32_t decode_at(const std::string& b, std::size_t pos, std::size_t& len) {
        unsigned char c = static_cast<unsigned char>(b[pos]);
        if (c < 0x80) { len = 1; return static_cast<char32_t>(c); }

        int n = 0;
        char32_t cp = 0;
        if      ((c & 0xE0) == 0xC0) { n = 2; cp = static_cast<char32_t>(c & 0x1F); }
        else if ((c & 0xF0) == 0xE0) { n = 3; cp = static_cast<char32_t>(c & 0x0F); }
        else if ((c & 0xF8) == 0xF0) { n = 4; cp = static_cast<char32_t>(c & 0x07); }
        else { len = 1; return REPLACEMENT; } // битый lead-байт

        if (pos + static_cast<std::size_t>(n) > b.size()) { len = 1; return REPLACEMENT; }
        for (int i = 1; i < n; i++) {
            unsigned char cc = static_cast<unsigned char>(b[pos + static_cast<std::size_t>(i)]);
            if ((cc & 0xC0) != 0x80) { len = 1; return REPLACEMENT; }
            cp = (cp << 6) | static_cast<char32_t>(cc & 0x3F);
        }
        len = static_cast<std::size_t>(n);
        return cp;
    }

    // ------------------------------------------------------------------------
    // 2. UTF-8 энкодер: кодпоинт → 1..4 байта
    // ------------------------------------------------------------------------
    static std::string to_utf8(char32_t cp) {
        std::string out;
        if (cp <= 0x7F) {
            out += static_cast<char>(cp);
        } else if (cp <= 0x7FF) {
            out += static_cast<char>(0xC0 | (cp >> 6));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp <= 0xFFFF) {
            out += static_cast<char>(0xE0 | (cp >> 12));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            out += static_cast<char>(0xF0 | (cp >> 18));
            out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        }
        return out;
    }

private:
    // байтовая позиция символа №index; если index за концом — bytes_.size()
    std::size_t byte_offset(std::size_t index) const {
        std::size_t pos = 0;
        for (std::size_t i = 0; i < index && pos < bytes_.size(); i++) {
            std::size_t len = 1;
            decode_at(bytes_, pos, len);
            pos += len;
        }
        return pos;
    }

public:
    UString() = default;

    // ЛОВУШКА (copy-initialization): при записи UString u = "привет";
    // разрешена только ОДНА пользовательская конверсия. Без этого конструктора
    // компилятору нужна цепочка const char* → string_view → UString (ДВЕ),
    // и он её отвергает. Прямая инициализация UString u{"привет"} работала бы
    // и без него (в ней конверсия только одна — аргумент в string_view).
    UString(const char* utf8) : bytes_(utf8) {}
    UString(std::string_view utf8) : bytes_(utf8) {}

    const std::string& bytes() const { return bytes_; }
    std::size_t byte_size() const { return bytes_.size(); }

    std::size_t size() const {              // O(n): число кодпоинтов
        std::size_t count = 0, pos = 0;
        while (pos < bytes_.size()) {
            std::size_t len = 1;
            decode_at(bytes_, pos, len);
            pos += len;
            count++;
        }
        return count;
    }

    char32_t at(std::size_t index) const {
        std::size_t pos = byte_offset(index);
        std::size_t len = 1;
        return decode_at(bytes_, pos, len);
    }

    // ------------------------------------------------------------------------
    // 3. Прокси для изменяемости: u[i] = U'П'
    // ------------------------------------------------------------------------
    // Внутри operator[] возвращается ВРЕМЕННЫЙ объект-окно на позицию byte_pos.
    // Чтение: `char32_t c = u[i];` вызывает operator char32_t().
    // Запись: `u[i] = U'П';` вызывает operator=(char32_t) — декодируем старую
    // длину символа, заменяем диапазон байтов на новый (std::string сам
    // сдвинет хвост строки и обновит размер).
    class CharProxy {
        UString* owner_;
        std::size_t byte_pos_;
    public:
        CharProxy(UString* o, std::size_t p) : owner_(o), byte_pos_(p) {}

        operator char32_t() const {
            std::size_t len = 1;
            return UString::decode_at(owner_->bytes_, byte_pos_, len);
        }

        CharProxy& operator=(char32_t cp) {
            std::size_t old_len = 1;
            UString::decode_at(owner_->bytes_, byte_pos_, old_len);
            owner_->bytes_.replace(byte_pos_, old_len, UString::to_utf8(cp));
            return *this;
        }
    };

    CharProxy operator[](std::size_t index) {
        return CharProxy(this, byte_offset(index));
    }

    // ------------------------------------------------------------------------
    // 4. Посимвольные операции
    // ------------------------------------------------------------------------
    void append(char32_t cp) { bytes_ += to_utf8(cp); }
    void append(std::string_view utf8) { bytes_ += utf8; }

    void insert(std::size_t index, std::string_view utf8) {
        bytes_.insert(byte_offset(index), utf8);
    }
    void insert(std::size_t index, char32_t cp) {
        insert(index, to_utf8(cp));
    }

    void erase(std::size_t index, std::size_t count = 1) {
        std::size_t start = byte_offset(index);
        std::size_t end = byte_offset(index + count);
        bytes_.erase(start, end - start);
    }

    UString substr(std::size_t index, std::size_t count) const {
        std::size_t start = byte_offset(index);
        std::size_t end = byte_offset(index + count);
        return UString(bytes_.substr(start, end - start));
    }

    std::size_t find(char32_t cp) const {   // индекс в символах, npos если нет
        static constexpr std::size_t npos = std::string::npos;
        std::size_t idx = 0, pos = 0;
        while (pos < bytes_.size()) {
            std::size_t len = 1;
            char32_t cur = decode_at(bytes_, pos, len);
            if (cur == cp) return idx;
            pos += len;
            idx++;
        }
        return npos;
    }

    // ------------------------------------------------------------------------
    // 5. Итератор: декодирует на лету, чтобы работал range-for
    // ------------------------------------------------------------------------
    struct Iterator {
        const UString* s;
        std::size_t pos;

        char32_t operator*() const {
            std::size_t len = 1;
            return decode_at(s->bytes_, pos, len);
        }
        Iterator& operator++() {
            std::size_t len = 1;
            decode_at(s->bytes_, pos, len);
            pos += len;
            return *this;
        }
        bool operator==(const Iterator& o) const { return pos == o.pos; }
        bool operator!=(const Iterator& o) const { return pos != o.pos; }
    };

    Iterator begin() const { return {this, 0}; }
    Iterator end() const { return {this, bytes_.size()}; }
};

// ----------------------------------------------------------------------------
// Демонстрация
// ----------------------------------------------------------------------------
int main() {
    UString u = "привет";
    std::cout << "байт: " << u.byte_size() << ", символов: " << u.size() << "\n"; // 12 и 6

    u[0] = U'П';                                // изменяемость, которой нет в Python!
    std::cout << u.bytes() << "\n";             // Привет

    u.append(U'!');                             // добавили кодпоинт
    u.insert(0, "🙂 ");                         // emoji — 4 байта UTF-8
    std::cout << u.bytes() << "\n";             // 🙂 Привет!
    std::cout << "символов теперь: " << u.size() << "\n";

    u.erase(0, 2);                              // удалили emoji + пробел по символам
    u.erase(u.size() - 1);                      // удалили '!'
    std::cout << u.bytes() << "\n";             // Привет

    UString sub = u.substr(0, 4);
    std::cout << "первые 4: " << sub.bytes() << "\n"; // Прив

    std::size_t pos = u.find(U'в');
    std::cout << "индекс 'в': " << pos << "\n"; // 3

    // Итерация по кодпоинтам: печатаем каждый в hex и как UTF-8
    for (char32_t cp : u)
        std::cout << UString::to_utf8(cp) << " (U+" << std::hex
                  << static_cast<unsigned int>(cp) << std::dec << ")\n";

    // Граница кодпоинтов и графем: e + combining acute (U+0301)
    UString accented = "e\u0301";               // выглядит как «é», но 2 кодпоинта
    std::cout << "e+U+0301: байт=" << accented.byte_size()
              << ", кодпоинтов=" << accented.size() << "\n";

    std::cout << "=== unicode_string демонстрация завершена ===\n";
    return 0;
}
