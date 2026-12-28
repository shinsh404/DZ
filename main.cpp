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
