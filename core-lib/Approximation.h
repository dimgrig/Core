#ifndef CORE_APPROXIMATION_H
#define CORE_APPROXIMATION_H

#include <QString>
#include <vector>

#include "core-lib-global.h"

CORE_LIB_EXPORT void ApproximationTest();

class CORE_LIB_EXPORT Approximation
{
public:
    explicit Approximation(int polynom_N,
                           const std::vector<double>& x_v,
                           const std::vector<double>& y_v,
                           QString* errorOut = nullptr);
    ~Approximation() = default;

    bool isValid() const { return !_polynom.empty(); }
    const std::vector<double>& polynom() const { return _polynom; }
    void get_polynom(std::vector<double> &polynom) const { polynom = _polynom; }

private:
    std::vector<double> _polynom;
};

#endif // CORE_APPROXIMATION_H
