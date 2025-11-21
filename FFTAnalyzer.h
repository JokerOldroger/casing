// FFT分析模块头文件（FFTAnalyzer.h）
#pragma once
#include <vector>
#include <cmath>
#include <afxmt.h>
#include <functional>
#include <thread>
#include <atomic>
#include <mutex>
#include <deque>
//#include <algorithm>
struct FrequencyRange {
    float low;
    float high;
};

class CFFTAnalyzer {
public:
    struct CalibrationResult {
        float backgroundMean = 0.0f;
        float backgroundStd = 0.0f;
        float autoThreshold = 0.0f;
    };
    CFFTAnalyzer();

    CCriticalSection m_csData;

    // 核心接口
    void AddData(float fAmplitude);
    bool CheckCasingEvent();
    void ResetCounter() { m_activeCount = 0; }
    void ResetBuffers();

    // 参数配置
    void SetThreshold(float fVal);                                                                          // 设置能量阈值
    void SetFrequencyBand(int nStartFreq, int nEndFreq);                                                    // 设置特征频段
    void SetBaselineBand(int nStartFreq, int nEndFreq);                                                     // 设置基础频段
    void SetWindowParams(int nSize, int nOverlap);                                                          // 设置窗口大小和重叠  
    void SetTargetDuration(int nSec) { m_targetDuration = nSec; }                                           // 设置目标时长   
    void SetCasingNo(int iNo) { m_casingCount = iNo; m_activeCount = 0; }                                   // 设置油管数量 
    int  GetCasingNo(float* fThreshold,int *iTime);                                                         // 得到油管数量 形参为当前能量阈值和延时 

    // 校准功能
    void StartEnergyThresholdCalibration(int nSeconds);                                                     // 开始能量阈值校验  
    void StopEnergyThresholdCalibration();                                                                  // 停止能量阈值校正    
    bool IsThresholdCalibrating() const { return m_bThresholdCalibrating; }                                 // 查询能量阈值校正状态
    void SetCalibrationCallback(std::function<void(float)> cb) { m_calibCallback = cb; }                    // 能量阈值校正过程的回调函数
    CalibrationResult GetCalibrationResult() const { return m_calibResult; }                                // 查询能量阈值校正结果

    void StartTimeCalibration(int nSeconds);                                                                // 时间校正 待完善                                                                                                              
    void StopTimeCalibration();                                                                             // 停止时间校正 待完善  
    bool IsTimeCalibrating() const { return m_bTimeCalibrating; }                                           // 查询时间校正状态 待完善  
    void SetEditUpdateCallback(std::function<void(const std::string&)> cb) { m_editUpdateCallback = cb; }   // 时间校正过程的回调函数 待完善 
 
    FrequencyRange AnalyzeMainFrequency(const std::vector<float>& signalData,                               // 扩展用，主频段分析。   待完善
    std::vector<float>& freqsOut,
    std::vector<float>& spectrumOut);


private:
    void InitializeHammingWindow();                                     // 初始化汉明窗
    void ProcessFrame();                                                // 监测过程调用
    void ProcessCalibrationFrame();                                     // 能量阈值校验过程调用

    void FFT(std::vector<float>& real, std::vector<float>& imag);       // 核心傅立叶变换
    float CalculateBandEnergy(const std::vector<float>& spectrum);      // 能量计算
    float CalculateWindowCorrectionFactor();                            // 计算窗口校正因子

    std::atomic<bool> m_bThresholdCalibrating{ false };                 // 能量阈值校正标志
    std::atomic<bool> m_bTimeCalibrating{ false };                      // 时间校正标志，待使用


    // 核心数据成员
    std::vector<float> m_buffer;            // 监测过程的实测数据缓冲
    std::vector<float> m_hammingWindow;     // 汉明窗
    int m_activeCount = 0;                  // 能量激活计数 基础算法：计数 > m_targetDuration 为一根油管           
    int m_casingCount = 0;                  // 油管数量
    float m_baseThreshold = 0.6f;           // 能量阈值
    
    // 动态阈值成员
    std::deque<float> m_energyPeaks;        // 双端队列 保存每根油管的窗口能量，长度为m_targetDuration
    float m_lastEnergy = 0.0f;              // 最后一根油管的平均能量 m_energyPeaks的均值
    int m_iPassNo = 0;                      // 


    // 分析参数
    int m_nWindowSize = 128;                // 窗口size
    int m_nOverlap = 64;                    // 窗口重叠size
    int m_nStartFreq = 90;                  // 特征频率低值
    int m_nEndFreq = 100;                   // 特征频率高值
    int m_targetStartIndex;                 // 目标频段索引起始值
    int m_targetEndIndex;                   // 目标频段索引结束值
    int m_nStartBaseFreq = 60;              // 基础频率低值
    int m_nEndBaseFreq = 70;                // 基础频率高值
    int m_nBaseStartIndex;
    int m_nBaseEndIndex;
    int m_targetDuration = 18;              // 目标持续时间
    float m_windowCorrection = 1.0f;        // 窗口校正因子  
    float m_fSampleRate = 200.0f;           // 默认采样率

    // 校准相关
    std::vector<float> m_calibrationEnergies;
    CalibrationResult m_calibResult;
    std::function<void(float)> m_calibCallback;
    std::function<void(const std::string&)> m_editUpdateCallback;
    std::thread m_calibThread;
    int  m_iCalibrationNo;
};


