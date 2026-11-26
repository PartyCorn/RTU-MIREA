#include <iostream>
#include <vector>
#include <chrono>
using namespace std;

int main() {
    setlocale(LC_ALL, "Russian");
    int m;
    cin >> m;
    vector<int> z(m), c(m);
    for (int i = 0; i < m; i++) cin >> z[i];
    // c[i] - дорога между городом i и i+1, c[m-1] - между последним и первым
    for (int i = 0; i < m; i++) cin >> c[i];

    int minZ = z[0];
    for (int i = 1; i < m; i++)
        if (z[i] < minZ) minZ = z[i];

    int cntBB = 0;      // число вариантов в методе ветвей и границ
    int cntBrute = 0;   // число вариантов при переборе
    bool equal = true;  // совпали ли результаты обоих методов

    for (int i = 0; i < m; i++) {
        auto start = chrono::high_resolution_clock::now();
        // ветвей и границ
        int best = z[i], bestCity = i, bestDir = 0; // 0 - на месте, 1 - по часовой, 2 - против
        cntBB++;
        for (int dir = 1; dir <= 2; dir++) {
            int cost = 0, j = i;
            for (int step = 1; step < m; step++) {
                if (dir == 1) {
                    cost += c[j];
                    j = (j + 1) % m;
                }
                else {
                    j = (j - 1 + m) % m;
                    cost += c[j];
                }
                cntBB++;
                if (cost + minZ >= best) break; // отсечение ветки
                if (cost + z[j] < best) {
                    best = cost + z[j];
                    bestCity = j;
                    bestDir = dir;
                }
            }
        }

        // полный перебор
        int bBest = z[i], bCity = i, bDir = 0;
        cntBrute++;
        for (int dir = 1; dir <= 2; dir++) {
            for (int k = 1; k < m; k++) {
                int cost = 0, j = i;
                for (int s = 0; s < k; s++) {
                    if (dir == 1) {
                        cost += c[j];
                        j = (j + 1) % m;
                    }
                    else {
                        j = (j - 1 + m) % m;
                        cost += c[j];
                    }
                }
                cntBrute++;
                if (cost + z[j] < bBest) {
                    bBest = cost + z[j];
                    bCity = j;
                    bDir = dir;
                }
            }
        }
        if (bBest != best) equal = false;

        cout << "Город " << i + 1 << ": заправка в городе " << bestCity + 1;
        if (bestDir == 0) cout << " (на месте)";
        else if (bestDir == 1) cout << ", по часовой стрелке";
        else cout << ", против часовой стрелки";

        auto end = chrono::high_resolution_clock::now();
        auto elapsed = chrono::duration_cast<chrono::microseconds>(end - start).count();
        cout << ", стоимость " << best << ", время " << elapsed << " мкс" << endl;
    }

    cout << "Вариантов перебора: " << cntBrute << endl;
    cout << "Вариантов метода ветвей и границ: " << cntBB << endl;
    cout << (equal ? "Результаты совпали" : "Результаты не совпали") << endl;
    return 0;
}
