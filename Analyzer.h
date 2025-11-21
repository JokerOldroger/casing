#pragma once

class CAnalyzer {
public:
    CAnalyzer();
    void PushData(double dAcc);       // 压入新数据
    bool Analyze();                  // 分析数据返回是否完成
    void Reset();                    // 重置状态

    // 可调参数
    double m_dThreshold = 0.5;       // 加速度阈值(m/s?)
    int m_nMinDuration = 200;        // 最小有效持续时间(ms)
    int m_nWindowSize = 100;         // 滑动窗口大小（单位：数据个数）

private:
    std::vector<double> m_buffer;    // 数据缓冲区
    bool m_bDetecting = false;       // 是否正在检测
    __int64 m_nStartTime = 0;        // 事件开始时间
};
