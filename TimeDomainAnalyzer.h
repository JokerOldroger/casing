#pragma once
#include <vector>

class CTimeDomainAnalyzer {
public:
    CTimeDomainAnalyzer() {}
    ~CTimeDomainAnalyzer() {}

    // 计算信号能量
    double CalculateEnergy(const std::vector<double>& signal) {
        double energy = 0;
        for (double value : signal) {
            energy += value * value;
        }
        return energy;
    }

    // 分析信号，判断是否下了一根油管
    bool AnalyzeSignal(const std::vector<double>& signal, double energyThreshold, int expectedDuration) {
        double energy = CalculateEnergy(signal);
        int duration = signal.size(); // 假设采样间隔为1
        return energy >= energyThreshold && duration >= expectedDuration;
    }
};