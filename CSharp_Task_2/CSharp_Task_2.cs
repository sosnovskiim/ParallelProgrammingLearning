using System;
using System.Diagnostics;
using System.Threading.Tasks;

class CSharp_Task_2
{
    const int N = 200;
    const double XScale = 100.0;

    static void Main()
    {
        int count = N + 1;

        var X = new double[count];
        for (int n = 0; n < count; n++)
        {
            X[n] = XScale * Math.Cos(n);
        }

        var sw = Stopwatch.StartNew();
        double sForeach = 0.0;
        foreach (double x in X)
        {
            sForeach += F(x);
        }
        sw.Stop();
        double foreachMs = sw.Elapsed.TotalMilliseconds;

        sw.Restart();
        double sParallel = 0.0;
        Parallel.ForEach(
            X,
            () => 0.0,
            (x, state, localSum) => localSum + F(x),
            localSum =>
            {
                double current, updated;
                do
                {
                    current = sParallel;
                    updated = current + localSum;
                }
                while (System.Threading.Interlocked.CompareExchange(
                    ref sParallel, updated, current) != current);
            });
        sw.Stop();
        double parallelMs = sw.Elapsed.TotalMilliseconds;

        Console.WriteLine($"Время foreach: {foreachMs / 1000:F3} сек.");
        Console.WriteLine($"Время Parallel.ForEach: {parallelMs / 1000:F3} сек.");
        Console.WriteLine(
            $"Ускорение foreach / Parallel.ForEach: {foreachMs / parallelMs:F1}x"
        );
    }

    static double F(double x)
    {
        double x2 = x * x;
        int K = Math.Max(20, (int)(20.0 * Math.Abs(x)));

        double sum = 0.0;

        for (int k = 1; k <= K; k++)
        {
            double k2 = (double)k * k;

            for (int j = 1; j <= K; j++)
            {
                double denom = x2 + k2 + (double)j * j;
                sum += x2 / denom * Math.Cos((k + j) * x);
            }
        }

        return sum;
    }
}
