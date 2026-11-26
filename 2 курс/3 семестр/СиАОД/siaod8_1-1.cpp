#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>
#include <string>
#include <algorithm>
#include <cstdlib>
#include <Windows.h>
using namespace std;

struct Sym {
    int ch;        // код байта 0..255
    int cnt;       // частота
    string code;   // код Шеннона-Фано
};

bool cmp(const Sym& a, const Sym& b) {
    if (a.cnt != b.cnt) return a.cnt > b.cnt;
    return a.ch < b.ch;
}

// делит v[l..r] на две части с близкими суммами частот
void build(vector<Sym>& v, int l, int r) {
    if (l >= r) return;
    int total = 0;
    for (int i = l; i <= r; i++) total += v[i].cnt;
    int sum = 0, best = l, bestDiff = total;
    for (int i = l; i < r; i++) {
        sum += v[i].cnt;
        int diff = abs(total - 2 * sum);
        if (diff < bestDiff) { bestDiff = diff; best = i; }
    }
    for (int i = l; i <= r; i++) v[i].code += (i <= best ? '0' : '1');
    build(v, l, best);
    build(v, best + 1, r);
}

// по таблице частот строит коды всех байтов
void makeCodes(int cnt[], string codes[]) {
    vector<Sym> v;
    for (int i = 0; i < 256; i++)
        if (cnt[i] > 0) v.push_back({i, cnt[i], ""});
    sort(v.begin(), v.end(), cmp);
    build(v, 0, (int)v.size() - 1);
    if (v.size() == 1) v[0].code = "0";
    for (auto& s : v) codes[s.ch] = s.code;
}

string readFile(const string& name) {
    ifstream f(name, ios::binary);
    stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

void compress(const string& in, const string& out) {
    string text = readFile(in);
    int cnt[256] = {0};
    for (unsigned char c : text) cnt[c]++;
    string codes[256];
    makeCodes(cnt, codes);

    // заголовок: длина текста и таблица частот
    ofstream f(out, ios::binary);
    int total = text.size();
    f.write((char*)&total, sizeof(total));
    f.write((char*)cnt, sizeof(cnt));

    // коды всех символов подряд, по 8 бит в байт
    string bits;
    for (unsigned char c : text) bits += codes[c];
    for (size_t i = 0; i < bits.size(); i += 8) {
        unsigned char b = 0;
        for (int j = 0; j < 8; j++) {
            b = b * 2;
            if (i + j < bits.size() && bits[i + j] == '1') b++;
        }
        f.write((char*)&b, 1);
    }
}

void decompress(const string& in, const string& out) {
    ifstream f(in, ios::binary);
    int total, cnt[256];
    f.read((char*)&total, sizeof(total));
    f.read((char*)cnt, sizeof(cnt));
    string codes[256];
    makeCodes(cnt, codes);   // те же коды, что при сжатии

    map<string, int> byCode;
    for (int i = 0; i < 256; i++)
        if (cnt[i] > 0) byCode[codes[i]] = i;

    string res, cur;
    unsigned char b;
    while ((int)res.size() < total && f.read((char*)&b, 1)) {
        for (int j = 7; j >= 0 && (int)res.size() < total; j--) {
            cur += ((b >> j) & 1) ? '1' : '0';
            if (byCode.count(cur)) {   // нашли код символа
                res += (char)byCode[cur];
                cur = "";
            }
        }
    }
    ofstream o(out, ios::binary);
    o << res;
}

int main() {
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
    compress("input.txt", "packed.sf");
    decompress("packed.sf", "restored.txt");

    string a = readFile("input.txt"), b = readFile("packed.sf");
    cout << "Исходный файл: " << a.size() << " байт" << endl;
    cout << "Сжатый файл: " << b.size() << " байт" << endl;
    cout << "Коэффициент сжатия: " << (double)a.size() / b.size() << endl;
    cout << "Процент сжатия: " << (1 - (double)b.size() / a.size()) * 100 << " %" << endl;
    if (a == readFile("restored.txt")) cout << "Файл восстановлен верно" << endl;
    else cout << "Ошибка восстановления" << endl;
    return 0;
}
