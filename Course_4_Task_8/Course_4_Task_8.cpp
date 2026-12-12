// conveyor-transformer.cpp 

#define _USE_MATH_DEFINES

#include <agents.h>
#include <chrono>
#include <cmath>
#include <iostream>
#include <locale.h>
#include <ppl.h>
#include <time.h>
#include <vector>

using namespace concurrency;
using namespace std;

typedef chrono::high_resolution_clock clk;

const int NNN = 20000;
const int Chunk = 200;
const int K_MAX = 200;
const double Y_PARAM = 1.5;

struct Stage1Result {
    double x;
    double f1;
};

Stage1Result Func1(double x) {
    double ax = std::fabs(x);
    double s = std::sqrt(ax);
    double ep = std::exp(s);
    double en = std::exp(-s);
    return { x, 1.0 / (en + ep) };
}

double Func2(Stage1Result s) {
    double y2 = Y_PARAM * Y_PARAM;
    double P = 1.0;
    for (int k = 0; k <= K_MAX; k++) {
        double ek = std::exp(std::sqrt((double)k));
        double sn = std::sin((k + 1.0) / (k + 2.0));
        double den = y2 + s.x * s.x + ek * sn;
        P *= std::cos(s.x / den);
    }
    return s.f1 * P;
}

void Sequential(const std::vector<double>& X, std::vector<double>& Z)
{
    for (size_t i = 0; i < X.size(); i++) {
        Z[i] = Func2(Func1(X[i]));
    }
}

template <class TIn, class TOut>
class Stage_Agent : public agent {
private:
    ISource<TIn>& _source;
    ITarget<TOut>& _target;
    TOut(*_func)(TIn);
public:
    Stage_Agent(
        ISource<TIn>& source, ITarget<TOut>& target, TOut(*func)(TIn)
    ) : _target(target), _source(source), _func(func) {}

protected:
    void run() {
        while (true) {
            asend(_target, _func(receive(_source)));
        }
    }
};

int main() {
    setlocale(LC_ALL, ".ACP");

    std::vector<double> X(NNN);
    for (int k = 0; k < NNN; k++) {
        X[k] = 10.0 * std::sin((double)k);
    }
    std::vector<double> Zseq(NNN), Z(NNN), Zt(NNN);

    auto t0 = clk::now();
    Sequential(X, Zseq);
    auto t1 = clk::now();
    double Time_seq = std::chrono::duration<double>(t1 - t0).count();
    cout << "Посл. время: " << Time_seq << " сек." << endl;

    unbounded_buffer<double> buf0;
    unbounded_buffer<Stage1Result> buf1;
    unbounded_buffer<double> buf2;

    Stage_Agent<double, Stage1Result> Stage1(buf0, buf1, Func1);
    Stage_Agent<Stage1Result, double> Stage2(buf1, buf2, Func2);

    Stage1.start();
    Stage2.start();

    const int ChunkLoc = NNN / 10;

    t0 = clk::now();
    for (int k = 0; k < ChunkLoc; k++) {
        send(buf0, X[k]);
    }
    for (int k = ChunkLoc; k < NNN; k++) {
        Z[k - ChunkLoc] = receive(buf2);
        send(buf0, X[k]);
    }
    for (int k = NNN - ChunkLoc; k < NNN; k++) {
        Z[k] = receive(buf2);
    }
    t1 = clk::now();
    double Time_agents = std::chrono::duration<double>(t1 - t0).count();
    cout << "Конвейер (агенты) время: " << Time_agents << " сек." << endl;

    transformer<double, Stage1Result> tA(Func1);
    transformer<Stage1Result, double> tB(Func2);
    tA.link_target(&tB);

    t0 = clk::now();
    for (int k = 0; k < ChunkLoc; k++) {
        send(tA, X[k]);
    }
    for (int k = ChunkLoc; k < NNN; k++) {
        Zt[k - ChunkLoc] = receive(tB);
        send(tA, X[k]);
    }
    for (int k = NNN - ChunkLoc; k < NNN; k++) {
        Zt[k] = receive(tB);
    }
    t1 = clk::now();
    double Time_transf = std::chrono::duration<double>(t1 - t0).count();
    cout << "Конвейер (transformer) время: " << Time_transf << " сек." << endl;

    double d_seq_ag = 0.0, d_seq_tr = 0.0, d_ag_tr = 0.0;
    for (int k = 0; k < NNN; k++) {
        d_seq_ag = std::max(d_seq_ag, std::fabs(Zseq[k] - Z[k]));
        d_seq_tr = std::max(d_seq_tr, std::fabs(Zseq[k] - Zt[k]));
        d_ag_tr = std::max(d_ag_tr, std::fabs(Z[k] - Zt[k]));
    }
    cout.precision(10);
    cout << "Разница посл. и agents: " << d_seq_ag << endl;
    cout << "Разница посл. и transformer: " << d_seq_tr << endl;
    cout << "Разница agents и transform: " << d_ag_tr << endl;
}
