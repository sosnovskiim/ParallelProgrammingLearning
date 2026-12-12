// Simps_Tst.cpp

#define _USE_MATH_DEFINES

#include <cmath>
#include <iostream>
#include <locale.h>
#include <ppl.h>
#include <time.h>

using namespace std;
using namespace concurrency;

const int NNN = 200000;
const double _Inf = 5000.0;
const int K_MAX = 100;

double f(double x, double y) {
    double ax = std::fabs(x);
    double sx = std::sqrt(ax);
    double e_pos = std::exp(sx);
    double e_neg = std::exp(-sx);

    double x2 = x * x;
    double y2 = y * y;

    double P = 1.0;
    for (int k = 0; k <= K_MAX; k++) {
        double ek = std::exp(std::sqrt((double)k));
        double c1 = std::cos(1.0 / (k + 1));
        double den = y2 + x2 + ek * c1;
        P *= std::cos(x / den);
    }

    return (1.0 / (e_neg + e_pos)) * P;
}

double Simps(double a, double b, int N, double y) {
    double h = (b - a) / (2.0 * N);
    double S1 = 0.0, S2 = 0.0;

    for (int k = 1; k < N; k++) {
        double Tmp = a + (2.0 * k - 1.0) * h;
        S1 += f(Tmp, y);
        S2 += f(Tmp + h, y);
    }
    S1 += f(b - h, y);

    return h * (f(a, y) + f(b, y) + 4.0 * S1 + 2.0 * S2) / 3.0;
}

double Concurrent_Simps(double a, double b, int N, double y) {
    double h = (b - a) / (2.0 * N);

    combinable<double> CS1([]() { return 0.0; });
    combinable<double> CS2([]() { return 0.0; });

    parallel_for(1, N, [a, h, y, &CS1, &CS2](int k) {
        double Tmp = a + (2.0 * k - 1.0) * h;
        CS1.local() += f(Tmp, y);
        CS2.local() += f(Tmp + h, y);
    });

    double S1 = CS1.combine([](double u, double v) { return u + v; });
    double S2 = CS2.combine([](double u, double v) { return u + v; });
    S1 += f(b - h, y);

    return h * (f(a, y) + f(b, y) + 4.0 * S1 + 2.0 * S2) / 3.0;
}

int main() {
    setlocale(LC_ALL, ".ACP");

    double y;
    cout << "y = ";
    cin >> y;

    double Time = clock();
    double F1 = Simps(0.0, _Inf, NNN, y);
    Time = (clock() - Time) / CLOCKS_PER_SEC;

    cout.precision(10);
    cout << "F(y) посл. = " << F1 << endl;
    cout << "Время посл. = " << Time << " сек." << endl;

    Time = clock();
    double F2 = Concurrent_Simps(0.0, _Inf, NNN, y);
    Time = (clock() - Time) / CLOCKS_PER_SEC;

    cout << "F(y) парал. = " << F2 << endl;
    cout << "Время парал. = " << Time << " сек." << endl;
    cout << "Разница = " << std::fabs(F1 - F2) << endl;
}
