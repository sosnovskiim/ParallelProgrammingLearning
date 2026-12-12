using System;
using System.Diagnostics;
using System.Threading.Tasks;

class CSharp_Task_1
{
    const int N = 200;
    const double XScale = 100.0;

    static void Main()
    {
        int count = N + 1;
        var yFor = new double[count];
        var yParallel = new double[count];

        var sw = Stopwatch.StartNew();
        for (int n = 0; n < count; n++)
        {
            double x = XScale * Math.Cos(n);
            yFor[n] = F(x);
        }
        sw.Stop();
        double forMs = sw.Elapsed.TotalMilliseconds;

        sw.Restart();
        Parallel.For(0, count, n =>
        {
            double x = XScale * Math.Cos(n);
            yParallel[n] = F(x);
        });
        sw.Stop();
        double parallelMs = sw.Elapsed.TotalMilliseconds;

        Console.WriteLine($"Время for: {forMs / 1000:F3} сек.");
        Console.WriteLine($"Время Parallel.For: {parallelMs / 1000:F3} сек.");
        Console.WriteLine(
            $"Ускорение for / Parallel.For: {forMs / parallelMs:F1}x"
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
