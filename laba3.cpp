#include <iostream>
#include <string>
#include <map> // структура данных, которая хранит элементы в парах «ключ/значение» (контейнер)
#include <vector> // подключение динамического массива
#include <fstream>
#include <sstream> // позволяет использовать строки - потоки 
#include <iomanip> // манипуляторы для форматирования вывода 
#include <algorithm> // общие алгоритмы (min, find и тд)
#include <ctime> // функции, связанные со временем 
#include <climits>  // int_max, int_min 
using namespace std;

// ЛОГИРОВАНИЕ (класс для записи событий в файл и вывода сообщений в консоль)
class Logger {
private: // можно использовать только внутри класса
    ofstream logFile;
    string logFileName;
    
public: // данные доступные извне
    Logger() : logFileName("log.txt") { // конструктор класса логер
        logFile.open(logFileName, ios::app); // app добавление в конец файла, а не перезапись
        if (logFile.is_open()) { // если открылся файл, то
            logFile << "\n НОВАЯ СЕССИЯ" << endl;
            logFile << "Время: " << getCurrentTime() << endl; // текущее время в виде строки
        }
    }
    
    ~Logger() { // деструктор класса логер (вызывается автоматически, при завершении программы/ выходе из функции)
        if (logFile.is_open()) {
            logFile << "КОНЕЦ СЕССИИ" << endl;
            logFile.close(); // закрываем файл, чтобы данные точно сохранились
        }
    }
    
    void log(const string& action) { // принимает  однк строку action это текст события, которое нужно записать в лог
        if (logFile.is_open()) {
            logFile << "[" << getCurrentTime() << "] " << action << endl; // добавляет время и текст
        }
        cout << "LOG" << action << endl; // дополнительно выводит это сообщение в консоль
    }
    
private: // приватный (вспомогательный метод) для получения времени в виде строки. доступен только в классе логер 
    string getCurrentTime() {
        time_t now = time(0);
        char* timeStr = ctime(&now); // преобразует в удобную строку
        string result(timeStr);
        result.pop_back(); // убираем \n
        return result;
    }
};

// ПРОВЕРКА ПРАВИЛЬНОСТИ ВВОДА
static bool isNonEmpty(const string& s) { // непустая ли строка 
    return !s.empty();
}
static bool isPositiveFloat(float x) { // положительное число для длины
    return x > 0.0f;
}
static bool isPositiveInt(int x) { // диаметр, количество цехов
    return x > 0;
}
static bool isValidWorkshops(int total, int working) { // проверка логики цехов
    return total >= 0 && working >= 0 && working <= total;
}

// КЛАСС ТРУБЫ (описание одной трубы с уникальным ID и различными характеристиками)
class Pipe {
private:
    static int nextId; // счётчик ID (общий для всех труб)
    int id;  // конкретный ID этой трубы
    string name;
    float length;
    int diameter;
    bool inRepair; // статус ремонта
    
public:
    // конструкторы
    Pipe() : id(0), name(""), length(0), diameter(0), inRepair(false) {} // пустой обьект без параметров
    Pipe(const string& n, float l, int d, bool repair)
        : id(0), name(n), length(l), diameter(d), inRepair(repair) {} // задаем значения при создании

    // присвоение ID (только при успешном добавлении)
    void assignNewId() { id = ++nextId; }

    // чтение полей
    int getId() const { return id; }
    string getName() const { return name; }
    float getLength() const { return length; }
    int getDiameter() const { return diameter; }
    bool isInRepair() const { return inRepair; }
    
    // изменение полей при редактировании
    void setName(const string& n) { name = n; }
    void setLength(float l) { length = l; }
    void setDiameter(int d) { diameter = d; }
    void setRepairStatus(bool status) { inRepair = status; }

    // при загрузке файлов идет продолжение ID
    static void syncNextId(int loadedId) { if (loadedId > nextId) nextId = loadedId; }
    static int getNextId() { return nextId; }
    
    // "форматированный" вывод
    friend ostream& operator<<(ostream& os, const Pipe& pipe) { //  friend оператор имеет доступ к приватным полям
        os << "ID: " << pipe.id << " | Название: " << pipe.name 
           << " | Длина: " << pipe.length << " км | Диаметр: " << pipe.diameter 
           << " мм | В ремонте: " << (pipe.inRepair ? "Да" : "Нет");
        return os; // возращаем поток обратно
    }

    // ввод данных напрямую из потока
    friend istream& operator>>(istream& is, Pipe& pipe) {
        cout << "Введите название трубы: ";
        getline(is, pipe.name);
        cout << "Введите длину (км): ";
        is >> pipe.length;
        cout << "Введите диаметр (мм): ";
        is >> pipe.diameter;
        cout << "В ремонте? (1 - да, 0 - нет): ";
        int repair;
        is >> repair;
        pipe.inRepair = (repair == 1);
        is.ignore(); // убирает новую строку после cin 
        return is;
    }
    
    // повтор из прошлого шага (превращение в строку)
    string serialize() const {
        return to_string(id) + "|" + name + "|" + to_string(length) + "|" + 
               to_string(diameter) + "|" + (inRepair ? "1" : "0");
    }
    
    // обратное действие (из строки в обьект)
    void deserialize(const string& data) {
        stringstream ss(data); // создаем поток
        string token;
        vector<string> tokens;
        while (getline(ss, token, '|')) { tokens.push_back(token); }
        if (tokens.size() >= 5) {
            id = stoi(tokens[0]);
            name = tokens[1];
            length = stof(tokens[2]);
            diameter = stoi(tokens[3]);
            inRepair = (tokens[4] == "1");
        }
    }
};

// КЛАСС КОМПРЕССОРНОЙ СТАНЦИИ
class CompressorStation {
private:
    static int nextId; // счётчик ID для КС
    int id; // секущий ID станции
    string name;
    int totalWorkshops; // всего цехов
    int workingWorkshops; // в работе
    string classification; 
    
public:
    CompressorStation() : id(0), name(""), totalWorkshops(0), 
                          workingWorkshops(0), classification("") {}
    CompressorStation(const string& n, int total, int working, const string& cls)
        : id(0), name(n), totalWorkshops(total), 
          workingWorkshops(working), classification(cls) {}

    // присвоение ID 
    void assignNewId() { id = ++nextId; }

    // при загрузке файлов идет продолжение ID
    static void syncNextId(int loadedId) { if (loadedId > nextId) nextId = loadedId; }
    static int getNextId() { return nextId; }
    
    // чтение приватных полей класса
    int getId() const { return id; }
    string getName() const { return name; }
    int getTotalWorkshops() const { return totalWorkshops; }
    int getWorkingWorkshops() const { return workingWorkshops; }
    string getClassification() const { return classification; }
    double getUnusedPercentage() const { // вычисляем процент неработающих цехов 
        if (totalWorkshops == 0) return 0;
        return ((double)(totalWorkshops - workingWorkshops) / totalWorkshops) * 100;
    }
    
    // изменение данных
    void setName(const string& n) { name = n; }
    void setTotalWorkshops(int total) { totalWorkshops = total; }
    void setWorkingWorkshops(int working) { 
        workingWorkshops = working; 
    }
    void setClassification(const string& cls) { classification = cls; }
    
    // форматированный вывод
    friend ostream& operator<<(ostream& os, const CompressorStation& cs) {
        os << "ID: " << cs.id << " | Название: " << cs.name 
           << " | Цехов всего: " << cs.totalWorkshops 
           << " | В работе: " << cs.workingWorkshops
           << " | Незадействовано: " << fixed << setprecision(1) 
           << cs.getUnusedPercentage() << "%"
           << " | Класс: " << cs.classification;
        return os;
    }
    
    friend istream& operator>>(istream& is, CompressorStation& cs) {
        cout << "Введите название КС: ";
        getline(is, cs.name);
        cout << "Введите количество цехов: ";
        is >> cs.totalWorkshops;
        cout << "Введите количество цехов в работе: ";
        is >> cs.workingWorkshops;
        is.ignore();
        cout << "Введите класс станции: ";
        getline(is, cs.classification);
        return is;
    }
    
    // ввод 
    string serialize() const {
        return to_string(id) + "|" + name + "|" + to_string(totalWorkshops) + "|" + 
               to_string(workingWorkshops) + "|" + classification;
    }
    
    // из строки в обьект
    void deserialize(const string& data) {
        stringstream ss(data);
        string token;
        vector<string> tokens;
        while (getline(ss, token, '|')) { tokens.push_back(token); }
        if (tokens.size() >= 5) {
            id = stoi(tokens[0]);
            name = tokens[1];
            totalWorkshops = stoi(tokens[2]);
            workingWorkshops = stoi(tokens[3]);
            classification = tokens[4];
        }
    }
};

// СИСТЕМА УПРАВЛЕНИЯ (трубами и станциями)
class GasNetworkSystem {
private:
    map<int, Pipe> pipes; // хранение труб по ID
    map<int, CompressorStation> stations;  // хранение КС по ID
    Logger logger; // запись действий
    
public:
    // добавляем трубу только если все данные корректны
    void addPipe() {
        string name = inputString("Введите название трубы: ");
        float length = input<float>("Введите длину (км): ", 0.0001f, 1e9f);
        int diameter = input<int>("Введите диаметр (мм): ", 1, INT_MAX);
        bool repair = inputBool("В ремонте? (1 - да, 0 - нет): ");
        
        // дополнительная проверка
        if (!isNonEmpty(name)) {
            cout << "Некорректное название. Труба не сохранена." << endl;
            logger.log("ОТКЛОНЕНО: добавление трубы — пустое название");
            return;
        }
        if (!isPositiveFloat(length)) {
            cout << "Некорректная длина. Труба не сохранена." << endl;
            logger.log("ОТКЛОНЕНО: добавление трубы — длина <= 0");
            return;
        }
        if (!isPositiveInt(diameter)) {
            cout << "Некорректный диаметр. Труба не сохранена." << endl;
            logger.log("ОТКЛОНЕНО: добавление трубы — диаметр <= 0");
            return;
        }

        // если все проверки пройдены
        Pipe pipe;
        pipe.setName(name);
        pipe.setLength(length);
        pipe.setDiameter(diameter);
        pipe.setRepairStatus(repair);
        pipe.assignNewId();                  

        // сохраняем в контейнер
        pipes[pipe.getId()] = pipe;
        logger.log("Добавлена труба ID: " + to_string(pipe.getId()) + " - " + pipe.getName());
        cout << "Труба добавлена: " << pipe << endl;
    }
    
    // добавление КС
    void addStation() {
        string name = inputString("Введите название КС: ");
        int total = input<int>("Введите количество цехов: ", 0, INT_MAX);
        int working = input<int>("Введите количество цехов в работе: ", 0, INT_MAX);
        string cls = inputString("Введите класс станции: ");

        if (!isNonEmpty(name)) {
            cout << "Некорректное название. Станция не сохранена." << endl;
            logger.log("ОТКЛОНЕНО: добавление КС — пустое название");
            return;
        }
        if (total < 0) {
            cout << "Общее число цехов не может быть отрицательным. Станция не сохранена." << endl;
            logger.log("ОТКЛОНЕНО: добавление КС — total < 0");
            return;
        }
        if (!isValidWorkshops(total, working)) {
            cout << "Работающих цехов не может быть больше общего числа. Станция не сохранена." << endl;
            logger.log("ОТКЛОНЕНО: добавление КС — working > total");
            return;
        }

        CompressorStation station;
        station.setName(name);
        station.setTotalWorkshops(total);
        station.setWorkingWorkshops(working);
        station.setClassification(cls);
        station.assignNewId();

        stations[station.getId()] = station;
        logger.log("Добавлена КС ID: " + to_string(station.getId()) + " - " + station.getName());
        cout << "КС добавлена: " << station << endl;
    }
    
    // просмотр всех объектов (всё, что есть в системе)
    void viewAll() {
        cout << "\n=== ТРУБЫ ===" << endl;
        if (pipes.empty()) {
            cout << "Труб нет." << endl;
        } else {
            for (map<int, Pipe>::const_iterator it = pipes.begin(); it != pipes.end(); ++it) {
                cout << it->second << endl;
            }
        }
        
        cout << "\n=== КОМПРЕССОРНЫЕ СТАНЦИИ ===" << endl;
        if (stations.empty()) {
            cout << "КС нет." << endl;
        } else {
            for (map<int, CompressorStation>::const_iterator it = stations.begin(); it != stations.end(); ++it) {
                cout << it->second << endl;
            }
        }
        logger.log("Просмотр всех объектов");
    }
    
    // редактирование объекта (по ID)
    template<typename T, typename Container>
    void editObject(Container& container, const string& objectType, const string& objectName) {
        if (container.empty()) {
            cout << objectName << " нет!" << endl;
            return;
        }
        
        int id = input<int>("Введите ID " + objectName + " для редактирования: ", 1, INT_MAX);
        typename Container::iterator it = container.find(id);
        if (it == container.end()) {
            cout << objectName << " с таким ID не найдена!" << endl;
            return;
        }
        
        cout << "Текущие данные: " << it->second << endl;

        editObjectMenu(it->second, id, objectType);
    }
    
    // меню редактирования для трубы (возможные изменения)
    void editObjectMenu(Pipe& pipe, int id, const string& /*type*/) {
        cout << "1. Изменить статус ремонта" << endl;
        cout << "2. Изменить название" << endl;
        cout << "3. Изменить длину" << endl;
        cout << "4. Изменить диаметр" << endl;
        
        int choice = input<int>("Выберите действие: ", 1, 4);
        
        switch (choice) {
            case 1: {
                bool newStatus = inputBool("Новый статус ремонта (1 - да, 0 - нет): ");
                pipe.setRepairStatus(newStatus);
                logger.log("Изменен статус ремонта трубы ID: " + to_string(id));
                break;
            }
            case 2: {
                string newName = inputString("Новое название: ");
                if (!isNonEmpty(newName)) {
                    cout << "Пустое название запрещено." << endl;
                    break;
                }
                pipe.setName(newName);
                logger.log("Изменено название трубы ID: " + to_string(id));
                break;
            }
            case 3: {
                float newLength = input<float>("Новая длина (км): ", 0.0001f, 1e9f);
                if (!isPositiveFloat(newLength)) {
                    cout << "Длина должна быть > 0." << endl;
                    break;
                }
                pipe.setLength(newLength);
                logger.log("Изменена длина трубы ID: " + to_string(id));
                break;
            }
            case 4: {
                int newDiameter = input<int>("Новый диаметр (мм): ", 1, INT_MAX);
                if (!isPositiveInt(newDiameter)) {
                    cout << "Диаметр должен быть > 0." << endl;
                    break;
                }
                pipe.setDiameter(newDiameter);
                logger.log("Изменен диаметр трубы ID: " + to_string(id));
                break;
            }
        }
    }
    
    // меню редактирования для КС
    void editObjectMenu(CompressorStation& station, int id, const string& /*type*/) {
        cout << "1. Запустить цех" << endl;
        cout << "2. Остановить цех" << endl;
        cout << "3. Изменить название" << endl;
        cout << "4. Изменить класс" << endl;
        
        int choice = input<int>("Выберите действие: ", 1, 4);
        
        switch (choice) {
            case 1: { // +1 работающий цех (только если не превысим total)
                int total = station.getTotalWorkshops();
                int working = station.getWorkingWorkshops();
                if (isValidWorkshops(total, working + 1)) {
                    station.setWorkingWorkshops(working + 1);
                    logger.log("Запущен цех на КС ID: " + to_string(id));
                } else {
                    cout << "Нельзя запустить больше, чем общее число цехов!" << endl;
                }
                break;
            }
            case 2: { // -1 работающий цех (не ниже 0)
                int working = station.getWorkingWorkshops();
                if (working > 0) {
                    station.setWorkingWorkshops(working - 1);
                    logger.log("Остановлен цех на КС ID: " + to_string(id));
                } else {
                    cout << "Нет работающих цехов!" << endl;
                }
                break;
            }
            case 3: {
                string newName = inputString("Новое название: ");
                if (!isNonEmpty(newName)) {
                    cout << "Пустое название запрещено." << endl;
                    break;
                }
                station.setName(newName);
                logger.log("Изменено название КС ID: " + to_string(id));
                break;
            }
            case 4: {
                string newClass = inputString("Новый класс: ");
                station.setClassification(newClass);
                logger.log("Изменен класс КС ID: " + to_string(id));
                break;
            }
        }
    }
    
    // редактирование трубы
    void editPipe() { editObject<Pipe>(pipes, "pipe", "трубы"); }
    
    // редактирование КС
    void editStation() { editObject<CompressorStation>(stations, "station", "КС"); }
    
    template<typename T, typename Container>
    void deleteObject(Container& container, const string& objectName) {
        if (container.empty()) {
            cout << objectName << " нет!" << endl;
            return;
        }
        
        int id = input<int>("Введите ID " + objectName + " для удаления: ", 1, INT_MAX);
        typename Container::iterator it = container.find(id);
        if (it == container.end()) {
            cout << objectName << " с таким ID не найдена!" << endl;
            return;
        }
        
        cout << "Удаляемая " << objectName << ": " << it->second << endl;
        if (inputBool("Подтвердить удаление? (1 - да, 0 - нет): ")) {
            container.erase(it);
            logger.log("Удалена " + objectName + " ID: " + to_string(id));
            cout << objectName << " удалена!" << endl;
        }
    }
    
    // удаление трубы
    void deletePipe() { deleteObject<Pipe>(pipes, "труба"); }
    
    // удаление КС
    void deleteStation() { deleteObject<CompressorStation>(stations, "КС"); }
    
    // поиск труб
    struct PipeNamePredicate {
        string name;
        PipeNamePredicate(const string& n) : name(n) {}
        bool operator()(const Pipe& pipe) const { return pipe.getName().find(name) != string::npos; }
    };
    struct PipeRepairPredicate {
        bool status;
        PipeRepairPredicate(bool s) : status(s) {}
        bool operator()(const Pipe& pipe) const { return pipe.isInRepair() == status; }
    };
    
    // поискк КС
    struct StationNamePredicate {
        string name;
        StationNamePredicate(const string& n) : name(n) {}
        bool operator()(const CompressorStation& station) const { return station.getName().find(name) != string::npos; }
    };
    struct StationUnusedPredicate {
        double minPercentage;
        StationUnusedPredicate(double p) : minPercentage(p) {}
        bool operator()(const CompressorStation& station) const { return station.getUnusedPercentage() >= minPercentage; }
    };
    
    // универсальный поиск труб по предикату
    template<typename Predicate>
    vector<int> findPipes(Predicate pred) {
        vector<int> result;
        for (map<int, Pipe>::const_iterator it = pipes.begin(); it != pipes.end(); ++it) {
            if (pred(it->second)) result.push_back(it->first);
        }
        return result;
    }
    
    // универсальный поиск КС по предикату
    template<typename Predicate>
    vector<int> findStations(Predicate pred) {
        vector<int> result;
        for (map<int, CompressorStation>::const_iterator it = stations.begin(); it != stations.end(); ++it) {
            if (pred(it->second)) result.push_back(it->first);
        }
        return result;
    }
    
    // пакетное редактирование труб (редактирование нескольких труб или их удаление)
    void batchEditPipes() {
        cout << "\n=== ПАКЕТНОЕ РЕДАКТИРОВАНИЕ ТРУБ ===" << endl;
        cout << "1. Поиск по названию" << endl;
        cout << "2. Поиск по статусу ремонта" << endl;
        cout << "3. Редактировать все трубы" << endl;
        
        int choice = input<int>("Выберите критерий поиска: ", 1, 3);
        vector<int> foundIds;
        
        switch (choice) {
            case 1: {
                string name = inputString("Введите название для поиска: ");
                foundIds = findPipes(PipeNamePredicate(name));
                break;
            }
            case 2: {
                bool repairStatus = inputBool("В ремонте? (1 - да, 0 - нет): ");
                foundIds = findPipes(PipeRepairPredicate(repairStatus));
                break;
            }
            case 3: {
                for (map<int, Pipe>::const_iterator it = pipes.begin(); it != pipes.end(); ++it) {
                    foundIds.push_back(it->first);
                }
                break;
            }
        }
        
        if (foundIds.empty()) {
            cout << "Трубы не найдены!" << endl;
            return;
        }
        
        cout << "\nНайденные трубы:" << endl;
        for (vector<int>::const_iterator it = foundIds.begin(); it != foundIds.end(); ++it) {
            cout << pipes[*it] << endl;
        }
        
        cout << "\n1. Редактировать все найденные" << endl;
        cout << "2. Выбрать конкретные для редактирования" << endl;
        cout << "3. Удалить все найденные" << endl;
        cout << "4. Удалить выбранные" << endl;
        
        int action = input<int>("Выберите действие: ", 1, 4);
        
        vector<int> toEdit;
        if (action == 2 || action == 4) {
            cout << "Введите ID труб через пробел (или -1 для завершения): ";
            string input;
            getline(cin, input);
            stringstream ss(input);
            int id;
            while (ss >> id && id != -1) {
                if (find(foundIds.begin(), foundIds.end(), id) != foundIds.end()) {
                    toEdit.push_back(id);
                }
            }
        } else {
            toEdit = foundIds;
        }
        
        if (action == 1 || action == 2) {
            // редактирование полей
            cout << "1. Изменить статус ремонта" << endl;
            cout << "2. Изменить название" << endl;
            int editChoice = input<int>("Выберите что изменить: ", 1, 2);
            
            if (editChoice == 1) {
                bool newStatus = inputBool("Новый статус ремонта (1 - да, 0 - нет): ");
                for (vector<int>::const_iterator it = toEdit.begin(); it != toEdit.end(); ++it) {
                    pipes[*it].setRepairStatus(newStatus);
                }
                logger.log("Пакетное изменение статуса ремонта для " + to_string(toEdit.size()) + " труб");
            } else {
                string newName = inputString("Новое название: ");
                if (!isNonEmpty(newName)) {
                    cout << "Пустое название запрещено." << endl;
                } else {
                    for (vector<int>::const_iterator it = toEdit.begin(); it != toEdit.end(); ++it) {
                        pipes[*it].setName(newName);
                    }
                    logger.log("Пакетное изменение названия для " + to_string(toEdit.size()) + " труб");
                }
            }
        } else {
            // удаление
            if (inputBool("Подтвердить удаление? (1 - да, 0 - нет): ")) {
                for (vector<int>::const_iterator it = toEdit.begin(); it != toEdit.end(); ++it) {
                    pipes.erase(*it);
                }
                logger.log("Пакетное удаление " + to_string(toEdit.size()) + " труб");
                cout << "Удалено " << toEdit.size() << " труб!" << endl;
            }
        }
    }
    
    // сохранение контейнера в файл
    template<typename T, typename Container>
    void saveContainer(ofstream& file, const Container& container, const string& header) {
        file << header << endl;
        for (typename Container::const_iterator it = container.begin(); it != container.end(); ++it) {
            file << it->second.serialize() << endl;
        }
    }
    
    // загрузка контейнера из файла
    template<typename T, typename Container>
    void loadContainer(ifstream& file, Container& container) {
        string line;
        streampos pos;

        while (true) {
            pos = file.tellg(); // запоминаем позицию перед чтением
            if (!getline(file, line)) break; // конец файла — выходим
            if (line.empty()) continue;  // пропускаем пустые строки
            if (line == "PIPES:" || line == "STATIONS:") {
                file.seekg(pos);  // откатываемся к началу заголовка следующей секции
                break;
            }

            T obj;
            obj.deserialize(line);

            if (obj.getId() != 0) { // проверка на мусор
                container[obj.getId()] = obj;
            }
        }
    }
    
    // сохранение в файл
    void saveToFile() {
        string filename = inputString("Введите имя файла для сохранения: ");
        ofstream file(filename);
        if (!file.is_open()) {
            cout << "Ошибка открытия файла!" << endl;
            return;
        }
        
        saveContainer<Pipe>(file, pipes, "PIPES:");
        saveContainer<CompressorStation>(file, stations, "STATIONS:");
        
        file.close();
        logger.log("Сохранение в файл: " + filename);
        cout << "Данные сохранены в файл: " << filename << endl;
    }
    
    // загрузка из файла 
    void loadFromFile() {
        string filename = inputString("Введите имя файла для загрузки: ");
        ifstream file(filename);
        if (!file.is_open()) {
            cout << "Файл не найден!" << endl;
            return;
        }

        pipes.clear();
        stations.clear();

        string line;
        while (getline(file, line)) {
            if (line == "PIPES:") {
                loadContainer<Pipe>(file, pipes);
            }
            else if (line == "STATIONS:") {
                loadContainer<CompressorStation>(file, stations);
            }
        }

        // продолжаем начатый ID после загрузки
        int maxPipeId = 0;
        for (auto& p : pipes) if (p.first > maxPipeId) maxPipeId = p.first;
        Pipe::syncNextId(maxPipeId);

        int maxStationId = 0;
        for (auto& s : stations) if (s.first > maxStationId) maxStationId = s.first;
        CompressorStation::syncNextId(maxStationId);

        logger.log("Загрузка из файла: " + filename + 
                " (Pipes=" + to_string(pipes.size()) +
                ", Stations=" + to_string(stations.size()) + ")");
        cout << "Данные успешно загружены." << endl;
    }
    
    // ввод числа с проверкой диапазона 
    template<typename T>
    T input(const string& msg, T minVal, T maxVal) {
        T x;
        cout << msg;
        while (!(cin >> x) || x < minVal || x > maxVal) {
            cout << "Ошибка ввода. Введите снова: ";
            cin.clear();
            cin.ignore(10000, '\n');
        }
        cin.ignore();                         // Съедаем перевод строки
        return x;
    }
    
    // отдельная проверка (0/1)
    bool inputBool(const string& msg) {
        int v = input<int>(msg, 0, 1);
        return v == 1;
    }
    
    // ввод строки (непустой)
    string inputString(const string& msg) {
        string s;
        cout << msg;
        getline(cin, s);
        while (s.empty()) {
            cout << "Ошибка ввода. Введите снова: ";
            getline(cin, s);
        }
        return s;
    }
    
    // ГЛАВНОЕ МЕНЮ
    void run() {
        while (true) {
            cout << "\n=== СИСТЕМА УПРАВЛЕНИЯ ГАЗОВОЙ СЕТЬЮ ===" << endl;
            cout << "1. Добавить трубу" << endl;
            cout << "2. Добавить КС" << endl;
            cout << "3. Просмотр всех объектов" << endl;
            cout << "4. Редактировать трубу" << endl;
            cout << "5. Редактировать КС" << endl;
            cout << "6. Удалить трубу" << endl;
            cout << "7. Удалить КС" << endl;
            cout << "8. Поиск труб" << endl;
            cout << "9. Поиск КС" << endl;
            cout << "10. Пакетное редактирование труб" << endl;
            cout << "11. Сохранить в файл" << endl;
            cout << "12. Загрузить из файла" << endl;
            cout << "0. Выход" << endl;
            
            int choice = input<int>("Выберите действие: ", 0, 12);
            
            switch (choice) {
                case 1: addPipe(); break;
                case 2: addStation(); break;
                case 3: viewAll(); break;
                case 4: editPipe(); break;
                case 5: editStation(); break;
                case 6: deletePipe(); break;
                case 7: deleteStation(); break;
                case 8: searchPipes(); break;
                case 9: searchStations(); break;
                case 10: batchEditPipes(); break;
                case 11: saveToFile(); break;
                case 12: loadFromFile(); break;
                case 0: 
                    cout << "Выход..." << endl;
                    logger.log("Завершение работы программы");
                    return;
            }
        }
    }
    
    // поиск труб
    void searchPipes() {
        cout << "\n=== ПОИСК ТРУБ ===" << endl;
        cout << "1. По названию" << endl;
        cout << "2. По статусу ремонта" << endl;
        
        int choice = input<int>("Выберите критерий поиска: ", 1, 2);
        vector<int> foundIds;
        
        switch (choice) {
            case 1: {
                string name = inputString("Введите название для поиска: ");
                foundIds = findPipes(PipeNamePredicate(name));
                break;
            }
            case 2: {
                bool repairStatus = inputBool("В ремонте? (1 - да, 0 - нет): ");
                foundIds = findPipes(PipeRepairPredicate(repairStatus));
                break;
            }
        }
        
        if (foundIds.empty()) {
            cout << "Трубы не найдены!" << endl;
        } else {
            cout << "\nНайденные трубы:" << endl;
            for (vector<int>::const_iterator it = foundIds.begin(); it != foundIds.end(); ++it) {
                cout << pipes[*it] << endl;
            }
            logger.log("Поиск труб: найдено " + to_string(foundIds.size()) + " результатов");
        }
    }
    
    // поиск КС
    void searchStations() {
        cout << "\n=== ПОИСК КС ===" << endl;
        cout << "1. По названию" << endl;
        cout << "2. По проценту незадействованных цехов" << endl;
        
        int choice = input<int>("Выберите критерий поиска: ", 1, 2);
        vector<int> foundIds;
        
        switch (choice) {
            case 1: {
                string name = inputString("Введите название для поиска: ");
                foundIds = findStations(StationNamePredicate(name));
                break;
            }
            case 2: {
                double minPercentage = input<float>("Минимальный процент незадействованных цехов: ", 0, 100);
                foundIds = findStations(StationUnusedPredicate(minPercentage));
                break;
            }
        }
        
        if (foundIds.empty()) {
            cout << "КС не найдены!" << endl;
        } else {
            cout << "\nНайденные КС:" << endl;
            for (vector<int>::const_iterator it = foundIds.begin(); it != foundIds.end(); ++it) {
                cout << stations[*it] << endl;
            }
            logger.log("Поиск КС: найдено " + to_string(foundIds.size()) + " результатов");
        }
    }
};

// счетчик ID с нуля
int Pipe::nextId = 0;
int CompressorStation::nextId = 0;

int main() {
    GasNetworkSystem system;  // создаём систему
    system.run(); // запуск меню
    return 0;
}
