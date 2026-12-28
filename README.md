# ОТЧЁТ

**по домашнему заданию № 2 по курсу «Алгоритмизация и программирование»**

**Тема работы:** Связные списки.

**Выполнил:** студент группы ИУ8-14/6, Калявкин Родион Алексеевич  
**Проверил:** преподаватель Барыкин Дмитрий Васильевич

Москва, МГТУ — 2026

---

## 1. ЦЕЛЬ РАБОТЫ

Изучение устройства связных списков, работы с указателями и динамической памятью. Реализация основных операций над связным списком и работы с текстовыми файлами.

## 2. УСЛОВИЕ ЗАДАЧИ

Разработать программу «Связный список». При запуске программа должна принимать три параметра:

- `-t` — тип связного списка (от 1 до 4);
- `-c` — количество элементов;
- `-e` — элементы списка через запятую.

| Значение `-t` | Тип списка | Обозначение в файле |
|---|---|---|
| 1 | Однонаправленный | `>` |
| 2 | Двунаправленный | `<>` |
| 3 | Однонаправленный кольцевой | `>0` |
| 4 | Двунаправленный кольцевой | `<>0` |

При неверных параметрах или несовпадении количества элементов программа должна завершаться с ошибкой.

Программа должна содержать меню с возможностью добавления элемента, вывода списка, поиска всех вхождений элемента, удаления первого или всех вхождений, удаления всего списка, записи и чтения списка из файла. Меню повторяется до выбора действия 0. При попытке чтения из файла, если список уже существует, должна выводиться ошибка.

## 3. ОПИСАНИЕ РЕАЛИЗАЦИИ

Для хранения элемента используется структура `Node`, содержащая значение типа `string` и указатели `next` и `prev`. Класс `LinkedList` хранит указатели на первый и последний элементы, тип списка и признак его существования.

В однонаправленном списке используется указатель `next`, а в двунаправленном дополнительно заполняется `prev`. У кольцевых списков последний элемент указывает на первый. У двунаправленного кольцевого списка первый элемент также указывает на последний через `prev`.

Метод `add` добавляет элемент в конец. Методы `print` и `find` проходят по списку до его конца или до возвращения к первому узлу. Нумерация позиций при поиске начинается с единицы.

При удалении элементов кольцо временно размыкается, затем нужные узлы удаляются с помощью `delete`, соседние указатели меняются, а кольцо восстанавливается. Метод `clear` удаляет все узлы и освобождает память. Он также вызывается в деструкторе.

Методы `save` и `load` отвечают за запись и чтение файла. В первой строке файла находится обозначение типа списка, во второй — значения через запятую. Пустая вторая строка соответствует списку из нуля элементов. Значения хранятся как строки, поэтому могут быть как числами, так и словами. Запятые внутри элементов не допускаются.

Список, из которого удалили последний элемент, остается пустым списком. Чтобы считать другой список из файла, нужно выбрать пункт 5, удаляющий список целиком. После удаления списка можно создать новый список прежнего типа через добавление элемента или считать из файла список другого типа.

## 4. ТЕКСТ ПРОГРАММЫ С КОММЕНТАРИЯМИ

### 4.1. Файл `main.cpp`

```cpp
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <stdexcept>
#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

struct Node {
    string value;
    Node* next;
    Node* prev;

    Node(const string& value) {
        this->value = value;
        next = nullptr;
        prev = nullptr;
    }
};

// Разделение строки на элементы по запятой
bool split(string line, vector<string>& values) {
    values.clear();
    if (line.empty()) {
        return true;
    }

    size_t start = 0;
    while (true) {
        size_t end = line.find(',', start);
        string value = line.substr(start, end - start);
        if (value.empty() || value.find_first_of("\r\n") != string::npos) {
            return false;
        }
        values.push_back(value);
        if (end == string::npos) {
            break;
        }
        start = end + 1;
    }
    return true;
}

// Преобразование строки в целое число
bool readNumber(const string& text, int& number) {
    try {
        size_t pos;
        number = stoi(text, &pos);
        return pos == text.size();
    } catch (const exception&) {
        return false;
    }
}

class LinkedList {
private:
    Node* head;
    Node* tail;
    int type;
    bool exists;

    bool isDouble() const {
        return type == 2 || type == 4;
    }

    bool isRing() const {
        return type == 3 || type == 4;
    }

    // Временно размыкаем кольцо для удаления элементов
    void openRing() {
        if (head != nullptr) {
            tail->next = nullptr;
            head->prev = nullptr;
        }
    }

    // Восстанавливаем связи первого и последнего элементов
    void closeRing() {
        if (head != nullptr) {
            tail->next = isRing() ? head : nullptr;
            head->prev = isRing() && isDouble() ? tail : nullptr;
        }
    }

public:
    LinkedList(int type) {
        head = nullptr;
        tail = nullptr;
        this->type = type;
        exists = true;
    }

    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    ~LinkedList() {
        clear();
    }

    // Добавление элемента в конец списка
    void add(const string& value) {
        Node* node = new Node(value);
        if (head == nullptr) {
            head = node;
        } else {
            tail->next = node;
            if (isDouble()) {
                node->prev = tail;
            }
        }
        tail = node;
        closeRing();
        exists = true;
    }

    void print() const {
        if (head == nullptr) {
            cout << "Список пуст." << endl;
            return;
        }

        Node* current = head;
        do {
            cout << current->value;
            if (current != tail) {
                cout << (isDouble() ? " <-> " : " -> ");
            }
            current = current->next;
        } while (current != nullptr && current != head);
        if (isRing()) {
            cout << (isDouble() ? " <-> " : " -> ") << "(начало)";
        }
        cout << endl;
    }

    // Поиск всех вхождений, нумерация с единицы
    void find(const string& value) const {
        Node* current = head;
        int position = 1;
        bool found = false;
        if (current != nullptr) {
            do {
                if (current->value == value) {
                    if (!found) {
                        cout << "Позиции:";
                    }
                    cout << " " << position;
                    found = true;
                }
                position++;
                current = current->next;
            } while (current != nullptr && current != head);
        }
        if (!found) {
            cout << "Элемент не найден.";
        }
        cout << endl;
    }

    // Удаление первого или всех вхождений
    int remove(const string& value, bool all) {
        openRing();
        Node* current = head;
        Node* previous = nullptr;
        int count = 0;

        while (current != nullptr) {
            Node* next = current->next;
            if (current->value == value) {
                if (previous == nullptr) {
                    head = next;
                } else {
                    previous->next = next;
                }

                if (next != nullptr && isDouble()) {
                    next->prev = previous;
                }
                if (current == tail) {
                    tail = previous;
                }

                delete current;
                count++;
                if (!all) {
                    break;
                }
            } else {
                previous = current;
            }
            current = next;
        }
        closeRing();
        return count;
    }

    // Удаление списка и освобождение памяти
    void clear() {
        openRing();
        while (head != nullptr) {
            Node* next = head->next;
            delete head;
            head = next;
        }
        tail = nullptr;
        exists = false;
    }

    void save(const string& filename) const {
        if (!exists) {
            cout << "Ошибка: список не существует." << endl;
            return;
        }

        ofstream file(filename);
        if (!file) {
            cout << "Ошибка открытия файла." << endl;
            return;
        }

        const string types[] = {">", "<>", ">0", "<>0"};
        file << types[type - 1] << endl;

        Node* current = head;
        if (current != nullptr) {
            do {
                file << current->value;
                if (current != tail) {
                    file << ",";
                }
                current = current->next;
            } while (current != nullptr && current != head);
        }
        file << endl;
        file.close();
        if (file) {
            cout << "Список записан в файл." << endl;
        } else {
            cout << "Ошибка записи в файл." << endl;
        }
    }

    void load(const string& filename) {
        if (exists) {
            cout << "Ошибка: список уже существует." << endl;
            return;
        }

        ifstream file(filename);
        string marker, line, extra;
        if (!file || !getline(file, marker) || !getline(file, line) || getline(file, extra)) {
            cout << "Ошибка чтения файла." << endl;
            return;
        }

        // Учитываем файлы с переносами строк Windows
        if (!marker.empty() && marker.back() == '\r') {
            marker.pop_back();
        }
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        int newType;
        if (marker == ">") newType = 1;
        else if (marker == "<>") newType = 2;
        else if (marker == ">0") newType = 3;
        else if (marker == "<>0") newType = 4;
        else {
            cout << "Ошибка: неизвестный тип списка." << endl;
            return;
        }

        vector<string> values;
        if (!split(line, values)) {
            cout << "Ошибка: неверный формат элементов." << endl;
            return;
        }

        type = newType;
        exists = true;
        for (size_t i = 0; i < values.size(); i++) {
            add(values[i]);
        }
        cout << "Список считан из файла." << endl;
    }
};

// Проверяем параметры командной строки
bool readArguments(int argc, char* argv[], int& type, vector<string>& values) {
    if (argc != 7) {
        return false;
    }

    bool hasType = false, hasCount = false, hasElements = false;
    int count = 0;
    for (int i = 1; i < argc; i += 2) {
        string key = argv[i];
        string value = argv[i + 1];

        if (key == "-t" && !hasType) {
            if (!readNumber(value, type) || type < 1 || type > 4) {
                return false;
            }
            hasType = true;
        } else if (key == "-c" && !hasCount) {
            if (!readNumber(value, count) || count < 0) {
                return false;
            }
            hasCount = true;
        } else if (key == "-e" && !hasElements) {
            if (!split(value, values)) {
                return false;
            }
            hasElements = true;
        } else {
            return false;
        }
    }
    return hasType && hasCount && hasElements && values.size() == static_cast<size_t>(count);
}

void menu() {
    cout << endl << "1. Добавить элемент" << endl;
    cout << "2. Вывести список" << endl;
    cout << "3. Найти элемент" << endl;
    cout << "4. Удалить элемент" << endl;
    cout << "5. Удалить список" << endl;
    cout << "6. Записать список в файл" << endl;
    cout << "7. Считать список из файла" << endl;
    cout << "0. Выход" << endl;
    cout << "Выберите действие: " << endl;
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    int type = 0;
    vector<string> values;
    if (!readArguments(argc, argv, type, values)) {
        cerr << "Ошибка: неверные параметры запуска." << endl;
        cerr << "Пример: DZ -t 1 -c 3 -e 10,20,30" << endl;
        return 1;
    }

    LinkedList list(type);
    for (size_t i = 0; i < values.size(); i++) {
        list.add(values[i]);
    }

    string action, value, mode;
    while (true) {
        menu();
        if (!getline(cin, action) || action == "0") {
            break;
        }

        if (action == "1") {
            cout << "Введите элемент: " << endl;
            if (!getline(cin, value)) break;
            if (value.empty() || value.find_first_of(",\r\n") != string::npos) {
                cout << "Ошибка: элемент не должен быть пустым или содержать запятую." << endl;
            } else {
                list.add(value);
                cout << "Элемент добавлен." << endl;
            }
        } else if (action == "2") {
            list.print();
        } else if (action == "3") {
            cout << "Введите элемент для поиска: " << endl;
            if (!getline(cin, value)) break;
            list.find(value);
        } else if (action == "4") {
            cout << "Введите элемент для удаления: " << endl;
            if (!getline(cin, value)) break;
            cout << "1. Первое вхождение" << endl;
            cout << "2. Все вхождения" << endl;
            if (!getline(cin, mode)) break;
            if (mode == "1" || mode == "2") {
                cout << "Удалено элементов: " << list.remove(value, mode == "2") << endl;
            } else {
                cout << "Ошибка: неверное действие." << endl;
            }
        } else if (action == "5") {
            list.clear();
            cout << "Список удален." << endl;
        } else if (action == "6") {
            cout << "Введите имя файла: " << endl;
            if (!getline(cin, value)) break;
            list.save(value);
        } else if (action == "7") {
            cout << "Введите имя файла: " << endl;
            if (!getline(cin, value)) break;
            list.load(value);
        } else {
            cout << "Ошибка: неверное действие." << endl;
        }
    }
    return 0;
}
```

## 5. КОНТРОЛЬНЫЙ ПРИМЕР И РЕЗУЛЬТАТЫ РАБОТЫ

Параметры запуска:

```text
-t 4 -c 4 -e 10,20,10,30
```

Создается двунаправленный кольцевой список из четырех элементов. При выборе пункта 2 выводится:

```text
10 <-> 20 <-> 10 <-> 30 <-> (начало)
```

Поиск элемента 10:

```text
Позиции: 1 3
```

После удаления первого вхождения 10:

```text
Удалено элементов: 1
20 <-> 10 <-> 30 <-> (начало)
```

Затем добавляется элемент 10 и удаляются все его вхождения:

```text
Удалено элементов: 2
20 <-> 30 <-> (начало)
```

При записи полученного списка в файл `saved.txt` его содержимое имеет вид:

```text
<>0
20,30
```

При попытке считать список из файла до удаления текущего списка:

```text
Ошибка: список уже существует.
```

После выбора пункта 5 и чтения файла `input.txt`:

```text
Список удален.
Список считан из файла.
10 <-> 20 <-> 10 <-> 30 <-> (начало)
```

Проверка начального вывода остальных типов списка при тех же элементах:

| Тип | Результат |
|---|---|
| 1 | `10 -> 20 -> 10 -> 30` |
| 2 | `10 <-> 20 <-> 10 <-> 30` |
| 3 | `10 -> 20 -> 10 -> 30 -> (начало)` |
| 4 | `10 <-> 20 <-> 10 <-> 30 <-> (начало)` |

Проверка обработки ошибок:

| Параметры | Результат |
|---|---|
| `-t 1 -c 3 -e 10,20` | Ошибка: неверные параметры запуска. |
| `-t 5 -c 2 -e 10,20` | Ошибка: неверные параметры запуска. |
| `-t 1 -c 2 -x 10,20` | Ошибка: неверные параметры запуска. |
| `-t 1 -t 2 -e 10,20` | Ошибка: неверные параметры запуска. |

Проверены добавление и удаление элементов в различных типах списков, пустой список, поиск повторяющихся значений, сохранение и чтение каждого типа из файла, а также обработка неверных параметров. Полный вывод контрольного примера сохранен в файле `output.txt`.

## 6. ВЫВОД

В ходе выполнения домашнего задания реализованы четыре типа связного списка с использованием указателей и динамической памяти. Реализованы операции добавления, вывода, поиска и удаления элементов, а также чтение и запись списков в файлы с сохранением их типа. При завершении программы выделенная память освобождается.

## 7. СБОРКА И ЗАПУСК ПРОГРАММЫ

Проект использует CMake и стандарт C++11.

В CLion необходимо открыть папку проекта, перейти в Run → Edit Configurations и в поле Program arguments указать:

```text
-t 4 -c 4 -e 10,20,10,30
```

Рабочую директорию (Working directory) следует установить в папку проекта, чтобы программа могла открыть `input.txt` по имени.

Сборка и запуск из терминала:

```bash
cmake -S . -B build
cmake --build build
./build/DZ -t 4 -c 4 -e 10,20,10,30
```

Сборка с помощью g++ без CMake:

```bash
g++ -std=c++11 main.cpp -o DZ
./DZ -t 4 -c 4 -e 10,20,10,30
```

## 8. СОСТАВ ПРОЕКТА

| Файл | Назначение |
|---|---|
| `main.cpp` | Основная программа |
| `input.txt` | Пример файла для чтения списка |
| `output.txt` | Пример результатов работы |
| `CMakeLists.txt` | Настройки сборки проекта |
| `README.md` | Отчет по домашнему заданию |
