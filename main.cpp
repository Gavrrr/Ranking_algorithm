#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <sstream>

using namespace std;

// Структура для хранения номинала и количества купюр
struct Bill
{
    int denomination;
    int count;
};

// Функция для простого парсинга JSON (извлекает значения по ключам)
string getJsonValue(const string& json, const string& key)
{
    size_t pos = json.find("\"" + key + "\"");
    if (pos == string::npos) return "";
    pos = json.find(":", pos);
    if (pos == string::npos) return "";

    // Пропускаем пробелы
    pos++;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\n' || json[pos] == '\r'))
    {
        pos++;
    }

    // Если это строка
    if (json[pos] == '"')
    {
        size_t endPos = json.find("\"", pos + 1);
        return json.substr(pos + 1, endPos - pos - 1);
    }

    // Если это число или массив
    size_t endPos = pos;
    int brackets = 0;
    while (endPos < json.size())
    {
        if (json[endPos] == '[') brackets++;
        if (json[endPos] == ']') brackets--;
        if (brackets == 0 && (json[endPos] == ',' || json[endPos] == '}' || json[endPos] == '\n' || json[endPos] == '\r'))
        {
            break;
        }
        endPos++;
    }
    return json.substr(pos, endPos - pos);
}

// Парсинг массива wallet/dispense из строки JSON
vector<Bill> parseWallet(string walletStr)
{
    vector<Bill> result;
    // Убираем лишние пробелы и внешние скобки
    size_t start = walletStr.find('[');
    size_t end = walletStr.rfind(']');
    if (start == string::npos || end == string::npos || start >= end) return result;

    walletStr = walletStr.substr(start + 1, end - start - 1);

    size_t i = 0;
    while (i < walletStr.size())
    {
        if (walletStr[i] == '[')
        {
            size_t close = walletStr.find(']', i);
            if (close == string::npos) break;

            string pairStr = walletStr.substr(i + 1, close - i - 1);
            size_t comma = pairStr.find(',');
            if (comma != string::npos)
            {
                int denom = stoi(pairStr.substr(0, comma));
                int cnt = stoi(pairStr.substr(comma + 1));
                result.push_back({ denom, cnt });
            }
            i = close + 1;
        }
        else
        {
            i++;
        }
    }
    return result;
}

// Рекурсивный поиск подбором (Backtracking)
bool findDispense(int index, int remainingAmount, const vector<Bill>& available, vector<int>& currentSelection, vector<int>& bestSelection) {
    if (remainingAmount == 0)
    {
        bestSelection = currentSelection;
        return true; // Нашли точное решение
    }
    if (index >= available.size())
    {
        return false;
    }

    int denom = available[index].denomination;
    int maxPossible = min(available[index].count, remainingAmount / denom);

    // Жадный перебор: перебираем варианты от максимума к минимуму.
    // Так как массив уже отсортирован под стратегию, первый успешный путь будет оптимальным.
    for (int take = maxPossible; take >= 0; --take)
    {
        currentSelection[index] = take;
        if (findDispense(index + 1, remainingAmount - take * denom, available, currentSelection, bestSelection))
        {
            return true;
        }
    }
    return false;
}

int main()
{
    setlocale(LC_ALL, "Rus");
    // Чтение входного файла
    ifstream inFile("input.json");
    if (!inFile.is_open())
    {
        cerr << "Ошибка: не удалось открыть input.json" << endl;
        return 1;
    }

    stringstream buffer;
    buffer << inFile.rdbuf();
    string jsonContent = buffer.str();
    inFile.close();

    // Извлечение данных из JSON
    string walletRaw = getJsonValue(jsonContent, "wallet");
    string amountRaw = getJsonValue(jsonContent, "amount");
    string strategy = getJsonValue(jsonContent, "strategy");

    if (walletRaw.empty() || amountRaw.empty() || strategy.empty())
    {
        cerr << "Ошибка: некорректный формат input.json" << endl;
        return 1;
    }

    int amount = stoi(amountRaw);
    vector<Bill> wallet = parseWallet(walletRaw);

    // Сортировка купюр в зависимости от стратегии:
    // MAX -> Сначала крупные номиналы (чтобы максимизировать их количество при жадном поиске)
    // MIN -> Сначала мелкие номиналы (чтобы максимизировать их количество при жадном поиске)
    if (strategy == "MAX") {
        sort(wallet.begin(), wallet.end(), [](const Bill& a, const Bill& b)
            {
                return a.denomination > b.denomination;
            });
    }
    else if (strategy == "MIN") {
        sort(wallet.begin(), wallet.end(), [](const Bill& a, const Bill& b)
            {
                return a.denomination < b.denomination;
            });
    }

    vector<int> currentSelection(wallet.size(), 0);
    vector<int> bestSelection;

    bool success = findDispense(0, amount, wallet, currentSelection, bestSelection);

    // Формируем результат
    vector<Bill> dispense;
    if (success) {
        for (size_t i = 0; i < wallet.size(); ++i)
        {
            if (bestSelection[i] > 0)
            {
                dispense.push_back({ wallet[i].denomination, bestSelection[i] });
            }
        }
        // Для результирующего вывода можно отсортировать по возрастанию номинала (красивый тон)
        sort(dispense.begin(), dispense.end(), [](const Bill& a, const Bill& b)
            {
                return a.denomination < b.denomination;
            });
    }

    // Запись в выходной файл output.json
    ofstream outFile("output.json");
    outFile << "{\n  \"dispense\": [";
    for (size_t i = 0; i < dispense.size(); ++i)
    {
        outFile << "[" << dispense[i].denomination << ", " << dispense[i].count << "]";
        if (i + 1 < dispense.size())
        {
            outFile << ", ";
        }
    }
    outFile << "]\n}\n";
    outFile.close();

    return 0;
}