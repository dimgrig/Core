#include "Approximation.h"

#include <cmath>
#include <utility>

#include "Logger.h"
#include "TestRunner.h"

Approximation::Approximation(int polynom_N,
                             const std::vector<double>& x_v,
                             const std::vector<double>& y_v,
                             QString* errorOut)
{
    if (errorOut) errorOut->clear();

    if (x_v.size() != y_v.size()) {
        const QString msg = QStringLiteral("Размерности калибровочных точек не совпадают");
        qCWarning(logWarning) << "Approximation:" << msg;
        if (errorOut) *errorOut = msg;
        return;
    }

    if (polynom_N < 0 || static_cast<size_t>(polynom_N) >= x_v.size()) {
        const QString msg = QStringLiteral("Степень полинома должна быть меньше, чем количество калибровочных точек");
        qCWarning(logWarning) << "Approximation:" << msg;
        if (errorOut) *errorOut = msg;
        return;
    }

    const int K = polynom_N;
    const int N = static_cast<int>(x_v.size());
    const int M_size = K + 1;

    std::vector<double> a(M_size, 0.0);
    std::vector<double> b(M_size, 0.0);
    std::vector<std::vector<double>> sums(M_size, std::vector<double>(M_size, 0.0));

    // Матрица нормальных уравнений МНК
    for (int i = 0; i < M_size; ++i) {
        for (int j = 0; j < M_size; ++j) {
            double s = 0.0;
            for (int k = 0; k < N; ++k) {
                s += std::pow(x_v[k], i + j);
            }
            sums[i][j] = s;
        }
        double sb = 0.0;
        for (int k = 0; k < N; ++k) {
            sb += std::pow(x_v[k], i) * y_v[k];
        }
        b[i] = sb;
    }

    // Перестановка строк при нуле на главной диагонали
    for (int i = 0; i < M_size; ++i) {
        if (sums[i][i] == 0.0) {
            for (int j = 0; j < M_size; ++j) {
                if (j == i) continue;
                if (sums[j][i] != 0.0 && sums[i][j] != 0.0) {
                    std::swap(sums[i], sums[j]);
                    std::swap(b[i], b[j]);
                    break;
                }
            }
        }
    }

    // Прямой ход метода Гаусса
    for (int k = 0; k < M_size; ++k) {
        if (std::abs(sums[k][k]) < 1e-15) {
            const QString msg = QStringLiteral("Система нормальных уравнений вырождена");
            qCWarning(logWarning) << "Approximation:" << msg;
            if (errorOut) *errorOut = msg;
            return;
        }
        for (int i = k + 1; i < M_size; ++i) {
            const double factor = sums[i][k] / sums[k][k];
            for (int j = k; j < M_size; ++j) {
                sums[i][j] -= factor * sums[k][j];
            }
            b[i] -= factor * b[k];
        }
    }

    // Обратный ход
    for (int i = M_size - 1; i >= 0; --i) {
        double s = 0.0;
        for (int j = i + 1; j < M_size; ++j) {
            s += sums[i][j] * a[j];
        }
        a[i] = (b[i] - s) / sums[i][i];
    }

    _polynom = std::move(a);
}

void ApproximationTest()
{
    // y = 2*x + 1
    Approximation approx(1, {0.0, 1.0, 2.0, 3.0}, {1.0, 3.0, 5.0, 7.0});
    ASSERT(approx.isValid());
    ASSERT_EQUAL(static_cast<int>(approx.polynom().size()), 2);
    ASSERT(std::abs(approx.polynom()[0] - 1.0) < 1e-9);
    ASSERT(std::abs(approx.polynom()[1] - 2.0) < 1e-9);
}
