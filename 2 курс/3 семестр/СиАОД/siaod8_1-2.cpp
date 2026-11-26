#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <vector>
#include <map>
#include <string>
#include <algorithm>
#include <ctime>
#include <Windows.h>
#include <bitset>
using namespace std;

struct Node {
    string ch;   // символ, у внутренних узлов пусто
    int cnt;     // вес узла
    int l, r;    // номера потомков, у листа -1
};
vector<Node> t;  // все узлы дерева

// делит строку на символы UTF-8
vector<string> split(const string& s) {
    vector<string> res;
    size_t i = 0;
    while (i < s.size()) {
        unsigned char c = s[i];
        int len = 1;
        if ((c & 0xE0) == 0xC0) len = 2;
        else if ((c & 0xF0) == 0xE0) len = 3;
        else if ((c & 0xF8) == 0xF0) len = 4;
        res.push_back(s.substr(i, len));
        i += len;
    }
    return res;
}

string show(const string& c) {
    return c == " " ? "_" : c;
}

bool byCnt(const pair<string, int>& a, const pair<string, int>& b) {
    if (a.second != b.second) return a.second > b.second;
    return a.first < b.first;
}

// считает, сколько раз встречается каждый символ
vector<pair<string, int>> getFreq(const vector<string>& chars) {
    map<string, int> m;
    for (auto& c : chars) m[c]++;
    return vector<pair<string, int>>(m.begin(), m.end());
}

// сначала лёгкие узлы, при равном весе тот, что создан раньше
bool lighter(int a, int b) {
    if (t[a].cnt != t[b].cnt) return t[a].cnt < t[b].cnt;
    return a < b;
}

// строит дерево Хаффмана, возвращает номер корня
int buildTree(const vector<pair<string, int>>& freq) {
    t.clear();
    vector<int> alive;   // узлы, которые ещё не объединены
    for (auto& p : freq) {
        t.push_back({ p.first, p.second, -1, -1 });
        alive.push_back(t.size() - 1);
    }
    while (alive.size() > 1) {
        sort(alive.begin(), alive.end(), lighter);
        int a = alive[0], b = alive[1];   // два самых лёгких
        alive.erase(alive.begin(), alive.begin() + 2);
        t.push_back({ "", t[a].cnt + t[b].cnt, b, a });   // тяжёлый влево
        alive.push_back(t.size() - 1);
    }
    return alive[0];
}

// обход дерева: левая ветвь 0, правая 1
void getCodes(int v, string code, map<string, string>& codes) {
    if (t[v].l == -1) {
        codes[t[v].ch] = code.empty() ? "0" : code;
        return;
    }
    getCodes(t[v].l, code + "0", codes);
    getCodes(t[v].r, code + "1", codes);
}

// режим 1: строка ФИО, пункты 2.1-2.10
void fioMode() {
    string s = "курилов андрей игоревич";   // своё ФИО строчными буквами
    vector<string> chars = split(s);
    int n = chars.size();

    vector<pair<string, int>> freq = getFreq(chars);
    sort(freq.begin(), freq.end(), byCnt);
    int k = freq.size();

    cout << "Алфавит\tКол.вх.\tВероятн." << endl;
    for (auto& p : freq)
        cout << show(p.first) << "\t" << p.second << "\t"
        << fixed << setprecision(2) << (double)p.second / n << endl;

    int root = buildTree(freq);
    map<string, string> codes;
    getCodes(root, "", codes);
    cout << endl << "Коды символов:" << endl;
    for (auto& p : freq) cout << show(p.first) << "\t" << codes[p.first] << endl;

    cout << endl << "Закодированная строка:" << endl;
    int bits = 0;
    for (auto& c : chars) {
        cout << codes[c] << " ";
        bits += codes[c].size();
    }
    cout << endl << "Длина: " << bits << " бит" << endl;

    int L = 0;
    while ((1 << L) < k) L++;   // длина равномерного кода
    cout << "Равномерный код: " << L << " бит на символ" << endl;
    cout << "K (ASCII) = " << 8.0 * n / bits << endl;
    cout << "K (равномерный) = " << (double)L * n / bits << endl;

    double avg = 0, d = 0;
    for (auto& p : freq) avg += (double)p.second / n * codes[p.first].size();
    for (auto& p : freq) {
        double len = codes[p.first].size();
        d += (double)p.second / n * (len - avg) * (len - avg);
    }
    cout << "Средняя длина кода = " << avg << endl;
    cout << "Дисперсия = " << d << endl;
}

// режим 2: архивация файла input.txt
void fileMode() {
    clock_t start = clock();
    ifstream in("input.txt", ios::binary);
    stringstream ss;
    ss << in.rdbuf();
    string text = ss.str();

    vector<string> chars;
    for (char c : text) chars.push_back(string(1, c));   // символ = байт
    vector<pair<string, int>> freq = getFreq(chars);
    int root = buildTree(freq);
    map<string, string> codes;
    getCodes(root, "", codes);

    // заголовок: число символов, размер алфавита, символы с частотами
    ofstream f("packed.huf", ios::binary);
    int total = chars.size(), k = freq.size();
    f.write((char*)&total, sizeof(total));
    f.write((char*)&k, sizeof(k));
    for (auto& p : freq) {
        unsigned char len = p.first.size();
        f.write((char*)&len, 1);
        f.write(p.first.c_str(), len);
        f.write((char*)&p.second, sizeof(p.second));
    }

    // коды символов подряд, по 8 бит в байт
    string bits;
    for (auto& c : chars) bits += codes[c];
    for (size_t i = 0; i < bits.size(); i += 8) {
        unsigned char b = 0;
        for (int j = 0; j < 8; j++) {
            b = b * 2;
            if (i + j < bits.size() && bits[i + j] == '1') b++;
        }
        f.write((char*)&b, 1);
    }
    f.close();
    double ms = 1000.0 * (clock() - start) / CLOCKS_PER_SEC;

    ifstream g("packed.huf", ios::binary | ios::ate);
    double packed = g.tellg();
    cout << "Исходный файл: " << text.size() << " байт" << endl;
    cout << "Сжатый файл: " << packed << " байт" << endl;
    cout << "Коэффициент сжатия: " << text.size() / packed << endl;
    cout << "Процент сжатия: " << (1 - packed / text.size()) * 100 << " %" << endl;
    cout << "Время сжатия: " << ms << " мс" << endl;
    g.seekg(0);

    int count;
    g.read((char*)&count, sizeof(count));
    g.seekg(count * 5, ios::cur);

    char c;
    while (g.get(c)) {
        cout << bitset<8>(c) << " ";
    }
    cout << endl;
}

int main() {
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
    int mode;
    cout << "1 - строка ФИО, 2 - файл input.txt: ";
    cin >> mode;
    if (mode == 1) fioMode();
    else fileMode();
    return 0;
}
